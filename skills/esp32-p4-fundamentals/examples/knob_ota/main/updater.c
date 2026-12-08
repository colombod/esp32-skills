#include <string.h>
#include "esp_check.h"
#include "esp_event.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "knob_board.h"
#include "knob_wireless.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

static const char *TAG = "p4_knob_ota";
extern const char server_crt[] asm("_binary_server_crt_start");

static void got_ip(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    xEventGroupSetBits((EventGroupHandle_t)arg, BIT0);
}

static esp_err_t connect_station(void)
{
    wifi_config_t station = {0};
    size_t ssid_len = strlen(CONFIG_P4_OTA_SSID);
    size_t pass_len = strlen(CONFIG_P4_OTA_PASSWORD);
    if (!ssid_len || ssid_len > sizeof(station.sta.ssid) || pass_len > sizeof(station.sta.password)) {
        return ESP_ERR_INVALID_ARG;
    }
    memcpy(station.sta.ssid, CONFIG_P4_OTA_SSID, ssid_len);
    memcpy(station.sta.password, CONFIG_P4_OTA_PASSWORD, pass_len);

    ESP_RETURN_ON_ERROR(knob_board_prepare(), TAG, "board setup");
    ESP_RETURN_ON_ERROR(knob_wireless_init(), TAG, "SDIO companion initialization");
    ESP_RETURN_ON_ERROR(nvs_flash_init(), TAG, "open NVS");
    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "event loop");
    ESP_RETURN_ON_FALSE(esp_netif_create_default_wifi_sta(), ESP_ERR_NO_MEM, TAG, "station netif");
    wifi_init_config_t wifi = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&wifi), TAG, "companion Wi-Fi");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "station settings");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "station mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &station), TAG, "station credentials");
    EventGroupHandle_t ready = xEventGroupCreate();
    ESP_RETURN_ON_FALSE(ready, ESP_ERR_NO_MEM, TAG, "IP event group");
    // The event loop and its group live until reset in this one-shot factory app.
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, got_ip, ready), TAG, "IP handler");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start station");
    ESP_RETURN_ON_ERROR(esp_wifi_connect(), TAG, "connect station");
    EventBits_t bits = xEventGroupWaitBits(ready, BIT0, pdFALSE, pdTRUE, pdMS_TO_TICKS(30000));
    return (bits & BIT0) ? ESP_OK : ESP_ERR_TIMEOUT;
}

void app_main(void)
{
    if (strncmp(CONFIG_P4_OTA_URL, "https://", 8) != 0) {
        ESP_LOGE(TAG, "Configure the P4 knob OTA lab HTTPS URL");
        return;
    }
    esp_err_t err = connect_station();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Station setup stopped: %s", esp_err_to_name(err));
        return;
    }
    esp_sntp_config_t clock = ESP_NETIF_SNTP_DEFAULT_CONFIG(CONFIG_P4_OTA_NTP_HOST);
    err = esp_netif_sntp_init(&clock);
    if (err == ESP_OK) {
        err = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(30000));
        esp_netif_sntp_deinit();
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Clock synchronization failed: %s", esp_err_to_name(err));
        return;
    }
    const esp_http_client_config_t http = {.url = CONFIG_P4_OTA_URL, .cert_pem = server_crt};
    const esp_https_ota_config_t ota = {.http_config = &http};
    err = esp_https_ota(&ota);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "P4 application selected for next boot");
        esp_restart();
    }
    ESP_LOGE(TAG, "Update stopped: %s", esp_err_to_name(err));
}
