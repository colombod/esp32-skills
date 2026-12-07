#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

static const char *TAG = "ota_candidate";

void app_main(void)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_app_desc_t *app = esp_app_get_description();
    ESP_LOGI(TAG, "Running %s %s from %s", app->project_name, app->version, running->label);

    esp_ota_img_states_t state;
    esp_err_t err = esp_ota_get_state_partition(running, &state);
    if (err != ESP_OK || state != ESP_OTA_IMG_PENDING_VERIFY) {
        ESP_LOGI(TAG, "No pending OTA validation (state query: %s)", esp_err_to_name(err));
        return;
    }

    // Check the existing store without erasing it if initialization fails.
    err = nvs_flash_init();
#if CONFIG_OTA_DEMO_FAIL_HEALTH_CHECK
    ESP_LOGW(TAG, "Injected health-check failure");
#else
    if (err == ESP_OK) {
        err = esp_ota_mark_app_valid_cancel_rollback();
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Candidate marked valid");
        } else {
            ESP_LOGE(TAG, "Could not confirm candidate: %s", esp_err_to_name(err));
        }
        return;
    }
#endif

    ESP_LOGW(TAG, "Candidate rejected (NVS: %s), requesting rollback", esp_err_to_name(err));
    err = esp_ota_mark_app_invalid_rollback_and_reboot();
    ESP_LOGE(TAG, "Rollback returned: %s", esp_err_to_name(err));
}
