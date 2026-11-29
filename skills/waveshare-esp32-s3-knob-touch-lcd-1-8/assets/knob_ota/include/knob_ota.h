#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Feed bytes from the exact HTTPS offer the user approved. Use one update task. */
typedef struct knob_ota_writer knob_ota_writer;
typedef struct {
    const char *version;
    size_t bytes;
    uint8_t sha256[32];
} knob_ota_offer;

/* Blocking HTTPS download for a previously approved offer. No automatic reboot. */
esp_err_t knob_ota_download(const char *url, const knob_ota_offer *offer);
esp_err_t knob_ota_begin(const knob_ota_offer *offer, knob_ota_writer **writer);
esp_err_t knob_ota_write(knob_ota_writer *writer, const void *data, size_t bytes);
/* finish and abort consume the writer and clear the caller's pointer. */
esp_err_t knob_ota_finish(knob_ota_writer **writer);
void knob_ota_abort(knob_ota_writer **writer);
esp_err_t knob_ota_boot_health(bool settings_readable);
esp_err_t knob_ota_previous(char version[32]);
esp_err_t knob_ota_restore(void);

#ifdef __cplusplus
}
#endif
