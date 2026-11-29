#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef int esp_err_t;
enum {ESP_OK,ESP_FAIL,ESP_ERR_INVALID_ARG,ESP_ERR_INVALID_STATE,ESP_ERR_INVALID_SIZE,
      ESP_ERR_NO_MEM,ESP_ERR_INVALID_CRC,ESP_ERR_INVALID_VERSION};
typedef struct {uint32_t address, size;} esp_partition_t;
typedef struct {char project_name[32], version[32]; uint8_t app_elf_sha256[32];} esp_app_desc_t;
typedef int esp_ota_img_states_t;
enum {ESP_OTA_IMG_PENDING_VERIFY,ESP_OTA_IMG_VALID};
typedef int esp_ota_handle_t;
typedef int nvs_handle_t;
enum {NVS_READONLY,NVS_READWRITE};
typedef struct {uint8_t v;} mbedtls_sha256_context;
#define CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE 1
esp_err_t nvs_open(const char*,int,nvs_handle_t*);
esp_err_t nvs_set_blob(nvs_handle_t,const char*,const void*,size_t);
esp_err_t nvs_get_blob(nvs_handle_t,const char*,void*,size_t*);
esp_err_t nvs_commit(nvs_handle_t);
void nvs_close(nvs_handle_t);
const esp_partition_t *esp_ota_get_running_partition(void), *esp_ota_get_boot_partition(void),
                      *esp_ota_get_next_update_partition(const esp_partition_t*);
uint8_t esp_ota_get_app_partition_count(void);
const esp_app_desc_t *esp_app_get_description(void);
esp_err_t esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t*);
esp_err_t esp_partition_get_sha256(const esp_partition_t*,uint8_t*);
esp_err_t esp_ota_get_partition_description(const esp_partition_t*,esp_app_desc_t*);
esp_err_t esp_ota_begin(const esp_partition_t*,size_t,esp_ota_handle_t*);
esp_err_t esp_ota_write(esp_ota_handle_t,const void*,size_t);
esp_err_t esp_ota_end(esp_ota_handle_t),esp_ota_abort(esp_ota_handle_t);
esp_err_t esp_ota_set_boot_partition(const esp_partition_t*);
bool esp_ota_check_rollback_is_possible(void);
esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot(void), esp_ota_mark_app_valid_cancel_rollback(void);
void mbedtls_sha256_init(mbedtls_sha256_context*),mbedtls_sha256_free(mbedtls_sha256_context*);
int mbedtls_sha256_starts(mbedtls_sha256_context*,int);
int mbedtls_sha256_update(mbedtls_sha256_context*,const void*,size_t);
int mbedtls_sha256_finish(mbedtls_sha256_context*,uint8_t*);
