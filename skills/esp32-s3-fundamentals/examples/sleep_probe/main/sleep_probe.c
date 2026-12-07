#include <inttypes.h>
#include <stdbool.h>
#include "esp_attr.h"
#include "esp_chip_info.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "sdkconfig.h"

static const char *TAG = "sleep_probe";

#if CONFIG_FUNDAMENTALS_SLEEP_TRIAL
static RTC_DATA_ATTR uint32_t retained_marker;
static const uint32_t expected_marker = 0x51EEB007;

static bool woke_by_timer(void)
{
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 1, 0)
    return (esp_sleep_get_wakeup_causes() & (1U << ESP_SLEEP_WAKEUP_TIMER)) != 0;
#else
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
#endif
}

static esp_err_t run_trial(void)
{
    esp_err_t err = esp_sleep_enable_timer_wakeup(2000000ULL);
    if (err != ESP_OK) {
        return err;
    }
    ESP_LOGI(TAG, "Entering light sleep for about 2 s");
    int64_t start = esp_timer_get_time();
    err = esp_light_sleep_start();
    if (err != ESP_OK) {
        return err;
    }
    ESP_LOGI(TAG, "Light sleep returned after %" PRId64 " us", esp_timer_get_time() - start);
    if (!woke_by_timer()) {
        ESP_LOGE(TAG, "Light sleep woke from an unexpected source");
        return ESP_ERR_INVALID_STATE;
    }
    err = esp_sleep_enable_timer_wakeup(5000000ULL);
    if (err != ESP_OK) {
        return err;
    }
    retained_marker = expected_marker;
    ESP_LOGI(TAG, "Entering deep sleep for about 5 s");
    esp_deep_sleep_start();
}
#endif

void app_main(void)
{
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    esp_reset_reason_t reset = esp_reset_reason();
    ESP_LOGI(TAG, "target=%s IDF=%s chip_cores=%u scheduler_cores=%d reset_reason=%d",
             CONFIG_IDF_TARGET, esp_get_idf_version(), (unsigned)chip.cores,
             (int)configNUMBER_OF_CORES, (int)reset);
    ESP_LOGI(TAG, "Largest free block in bytes: internal DMA=%zu, PSRAM=%zu",
             heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT),
             heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
#if CONFIG_FUNDAMENTALS_SLEEP_TRIAL
    if (reset == ESP_RST_DEEPSLEEP) {
        bool timer = woke_by_timer();
        bool retained = retained_marker == expected_marker;
        ESP_LOGI(TAG, "Deep wake: timer=%d marker_ok=%d", (int)timer, (int)retained);
        retained_marker = 0;
    } else if (reset == ESP_RST_POWERON) {
        esp_err_t err = run_trial();
        ESP_LOGE(TAG, "Sleep trial stopped: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "Power-cycle to start the sleep trial");
    }
#endif
}
