#include "knob_ota.h"
#include <stdlib.h>
#include <string.h>
#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include "mbedtls/sha256.h"
#include "nvs.h"

typedef struct {
    uint32_t previous_address;
    uint8_t previous_hash[32];
    uint8_t candidate_elf[32];
} receipt;

struct knob_ota_writer {
    const esp_partition_t *next;
    esp_ota_handle_t handle;
    mbedtls_sha256_context hash;
    char version[32];
    size_t expected, received;
    uint8_t digest[32];
    receipt back;
    esp_err_t error;
};

static esp_err_t save_receipt(const receipt *value) {
    nvs_handle_t store;
    esp_err_t err = nvs_open("knob_ota", NVS_READWRITE, &store);
    if (err != ESP_OK) return err;
    err = nvs_set_blob(store, "previous", value, sizeof(*value));
    if (err == ESP_OK) err = nvs_commit(store);
    nvs_close(store);
    return err;
}

static bool valid_slot(const esp_partition_t *p) {
    esp_ota_img_states_t state;
    return p && esp_ota_get_state_partition(p, &state) == ESP_OK && state == ESP_OTA_IMG_VALID;
}

esp_err_t knob_ota_begin(const knob_ota_offer *offer, knob_ota_writer **out) {
    if (!out || *out || !offer || !offer->bytes || !offer->version ||
        !offer->version[0] || strnlen(offer->version, 32) >= 32) return ESP_ERR_INVALID_ARG;
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_partition_t *next = esp_ota_get_next_update_partition(NULL);
    if (esp_ota_get_app_partition_count() != 2 || !valid_slot(running) || !next || next == running ||
        esp_ota_get_boot_partition() != running) return ESP_ERR_INVALID_STATE;
    if (offer->bytes > next->size) return ESP_ERR_INVALID_SIZE;
    knob_ota_writer *w = calloc(1, sizeof(*w));
    if (!w) return ESP_ERR_NO_MEM;
    w->next = next;
    w->expected = offer->bytes;
    memcpy(w->digest, offer->sha256, 32);
    strcpy(w->version, offer->version);
    w->back.previous_address = running->address;
    esp_err_t err = esp_partition_get_sha256(running, w->back.previous_hash);
    mbedtls_sha256_init(&w->hash);
    if (err == ESP_OK && mbedtls_sha256_starts(&w->hash, 0)) err = ESP_FAIL;
    if (err == ESP_OK) err = esp_ota_begin(next, offer->bytes, &w->handle);
    if (err != ESP_OK) {
        mbedtls_sha256_free(&w->hash);
        free(w);
        return err;
    }
    *out = w;
    return ESP_OK;
}

esp_err_t knob_ota_write(knob_ota_writer *w, const void *data, size_t bytes) {
    if (!w) return ESP_ERR_INVALID_ARG;
    if (w->error != ESP_OK) return w->error;
    if (!bytes) return ESP_OK;
    if (!data || bytes > w->expected - w->received) return w->error = ESP_ERR_INVALID_SIZE;
    w->error = esp_ota_write(w->handle, data, bytes);
    if (w->error == ESP_OK && mbedtls_sha256_update(&w->hash, data, bytes)) w->error = ESP_FAIL;
    if (w->error == ESP_OK) w->received += bytes;
    return w->error;
}

void knob_ota_abort(knob_ota_writer **out) {
    if (!out || !*out) return;
    knob_ota_writer *w = *out;
    esp_ota_abort(w->handle);
    mbedtls_sha256_free(&w->hash);
    free(w);
    *out = NULL;
}

esp_err_t knob_ota_finish(knob_ota_writer **out) {
    if (!out || !*out) return ESP_ERR_INVALID_ARG;
    knob_ota_writer *w = *out;
    uint8_t hash[32];
    esp_err_t err = w->error;
    if (err == ESP_OK && (w->received != w->expected || mbedtls_sha256_finish(&w->hash, hash) ||
                          memcmp(hash, w->digest, 32))) err = ESP_ERR_INVALID_CRC;
    if (err != ESP_OK) {
        knob_ota_abort(out);
        return err;
    }
    err = esp_ota_end(w->handle);
    esp_app_desc_t candidate;
    if (err == ESP_OK) err = esp_ota_get_partition_description(w->next, &candidate);
    if (err == ESP_OK && (strncmp(candidate.project_name, esp_app_get_description()->project_name, 32) ||
                           strncmp(candidate.version, w->version, 32))) err = ESP_ERR_INVALID_VERSION;
    if (err == ESP_OK) {
        memcpy(w->back.candidate_elf, candidate.app_elf_sha256, 32);
        err = save_receipt(&w->back);
    }
    if (err == ESP_OK) err = esp_ota_set_boot_partition(w->next);
    mbedtls_sha256_free(&w->hash);
    free(w);
    *out = NULL;
    return err;
}

esp_err_t knob_ota_boot_health(bool settings_readable) {
    esp_ota_img_states_t state;
    esp_err_t err = esp_ota_get_state_partition(esp_ota_get_running_partition(), &state);
    if (err != ESP_OK || state != ESP_OTA_IMG_PENDING_VERIFY) return err;
    if (settings_readable && esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) return ESP_OK;
    return esp_ota_mark_app_invalid_rollback_and_reboot();
}

esp_err_t knob_ota_previous(char version[32]) {
    if (!version) return ESP_ERR_INVALID_ARG;
    version[0] = '\0';
    if (esp_ota_get_app_partition_count() != 2 ||
        esp_ota_get_boot_partition() != esp_ota_get_running_partition()) return ESP_ERR_INVALID_STATE;
    nvs_handle_t store;
    esp_err_t err = nvs_open("knob_ota", NVS_READONLY, &store);
    if (err != ESP_OK) return err;
    receipt back;
    size_t size = sizeof(back);
    err = nvs_get_blob(store, "previous", &back, &size);
    nvs_close(store);
    if (err != ESP_OK) return err;
    const esp_partition_t *p = esp_ota_get_next_update_partition(NULL);
    if (size != sizeof(back) || !valid_slot(esp_ota_get_running_partition()) || !valid_slot(p) ||
        p->address != back.previous_address || memcmp(back.candidate_elf, esp_app_get_description()->app_elf_sha256, 32))
        return ESP_ERR_INVALID_STATE;
    uint8_t hash[32];
    err = esp_partition_get_sha256(p, hash);
    if (err != ESP_OK) return err;
    if (memcmp(hash, back.previous_hash, 32)) return ESP_ERR_INVALID_CRC;
    esp_app_desc_t desc;
    err = esp_ota_get_partition_description(p, &desc);
    if (err == ESP_OK) {
        memcpy(version, desc.version, 31);
        version[31] = '\0';
    }
    return err;
}

esp_err_t knob_ota_restore(void) {
    char version[32];
    esp_err_t err = knob_ota_previous(version);
    if (err != ESP_OK) return err;
    if (!esp_ota_check_rollback_is_possible()) return ESP_ERR_INVALID_STATE;
    return esp_ota_mark_app_invalid_rollback_and_reboot();
}
