#include <stdint.h>
#include <stdio.h>
#include "driver/i2c_master.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static esp_err_t read_reg(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t *data, size_t size)
{
    return i2c_master_transmit_receive(dev, &reg, 1, data, size, 30);
}

static void write_reg(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t value)
{
    const uint8_t data[] = {reg, value};
    ESP_ERROR_CHECK(i2c_master_transmit(dev, data, sizeof(data), 30));
}

static i2c_master_dev_handle_t add_device(i2c_master_bus_handle_t bus, uint8_t address)
{
    i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = address, .scl_speed_hz = 100000,
    };
    i2c_master_dev_handle_t dev;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &config, &dev));
    return dev;
}

static int axis(const uint8_t *bytes)
{
    return (int16_t)(bytes[0] | (bytes[1] << 8));
}

static esp_err_t wait_self_test(i2c_master_dev_handle_t imu, int ready)
{
    for (unsigned i = 0; i < 60; ++i) {
        uint8_t status;
        esp_err_t err = read_reg(imu, 0x2d, &status, 1);
        if (err != ESP_OK || (status & 1) == ready) return err;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    return ESP_ERR_TIMEOUT;
}

static void self_test(i2c_master_dev_handle_t imu)
{
    write_reg(imu, 0x03, 0x87);
    esp_err_t ready = wait_self_test(imu, 1);
    write_reg(imu, 0x03, 0x07);
    esp_err_t clear = wait_self_test(imu, 0);
    uint8_t data[6];
    if (ready != ESP_OK || clear != ESP_OK || read_reg(imu, 0x51, data, sizeof(data)) != ESP_OK) {
        printf("PROBE self-test handshake or read failed\n");
        return;
    }
    printf("PROBE self-test x=%d y=%d z=%d scale=2048_counts_per_g\n",
           axis(data), axis(data + 2), axis(data + 4));
}

void app_main(void)
{
    i2c_master_bus_config_t config = {
        .i2c_port = I2C_NUM_0, .sda_io_num = GPIO_NUM_15, .scl_io_num = GPIO_NUM_14,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = 1,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus));

    printf("PROBE touch=%d expander=%d\n", i2c_master_probe(bus, 0x15, 30) == ESP_OK,
           i2c_master_probe(bus, 0x20, 30) == ESP_OK);
    i2c_master_dev_handle_t pmu = add_device(bus, 0x34);
    uint8_t id = 0, status = 0;
    esp_err_t pmu_err = read_reg(pmu, 0x03, &id, 1);
    esp_err_t status_err = read_reg(pmu, 0x00, &status, 1);
    printf("PROBE PMIC id=%02x read=%d status_read=%d VBUS=%d battery=%d\n",
           id, pmu_err == ESP_OK, status_err == ESP_OK, (status & 0x20) != 0, (status & 0x08) != 0);

    uint8_t address = i2c_master_probe(bus, 0x6b, 30) == ESP_OK ? 0x6b : 0x6a;
    i2c_master_dev_handle_t imu = add_device(bus, address);
    ESP_ERROR_CHECK(read_reg(imu, 0x00, &id, 1));
    printf("PROBE IMU address=%02x id=%02x\n", address, id);
    if (id != 0x05) {
        printf("PROBE unexpected IMU identity\n");
        vTaskDelay(pdMS_TO_TICKS(1500));
        esp_restart();
    }

    write_reg(imu, 0x60, 0xb0);
    vTaskDelay(pdMS_TO_TICKS(100));
    uint8_t reset = 0;
    ESP_ERROR_CHECK(read_reg(imu, 0x4d, &reset, 1));
    printf("PROBE IMU reset=%02x\n", reset);
    write_reg(imu, 0x02, 0x40); // Auto-increment, little-endian.
    if (reset == 0x80) self_test(imu);
    write_reg(imu, 0x03, 0x27); // ±8 g, 62.5 Hz.
    write_reg(imu, 0x08, 0x01); // Accelerometer only.
    vTaskDelay(pdMS_TO_TICKS(100));

    uint32_t last = UINT32_MAX;
    unsigned fresh = 0, clipped = 0, failures = 0;
    for (unsigned i = 0; i < 400; ++i) {
        uint8_t stamp[3], raw[6];
        if (read_reg(imu, 0x30, stamp, sizeof(stamp)) != ESP_OK ||
            read_reg(imu, 0x35, raw, sizeof(raw)) != ESP_OK) {
            ++failures;
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        uint32_t tick = stamp[0] | ((uint32_t)stamp[1] << 8) | ((uint32_t)stamp[2] << 16);
        if (tick != last) {
            int x = axis(raw), y = axis(raw + 2), z = axis(raw + 4);
            ++fresh;
            if (x == INT16_MAX || x == INT16_MIN || y == INT16_MAX || y == INT16_MIN ||
                z == INT16_MAX || z == INT16_MIN) ++clipped;
            if (i % 5 == 0) printf("PROBE sample=%lu x=%d y=%d z=%d\n", (unsigned long)tick, x, y, z);
            last = tick;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    printf("PROBE done fresh=%u clipped=%u read_errors=%u\n", fresh, clipped, failures);
    fflush(stdout);
    vTaskDelay(pdMS_TO_TICKS(600));
    esp_restart();
}
