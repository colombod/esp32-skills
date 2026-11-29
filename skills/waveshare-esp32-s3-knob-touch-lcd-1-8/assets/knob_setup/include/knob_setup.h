#pragma once
#include <stdbool.h>
#include "cJSON.h"
#include "esp_err.h"
#include "esp_http_server.h"

#ifdef __cplusplus
extern "C" {
#endif
/* Keep this configuration and its strings alive while the service is registered.
   Device callbacks serialize access to their settings task/store. Return public error
   text or NULL for success. Add public result fields to the supplied JSON object. */
typedef struct {
    const char *product;
    const char *unit;
    bool (*setup_open)(void);
    bool (*pulse)(void);
    const char *(*settings)(const char *op, const cJSON *args, cJSON *result);
    const char *version; /* Optional public release and build identifiers for the picker. */
    const char *build;
} knob_setup;

/* On an existing HTTP server, register POST /api/setup. The request must arrive on
   WIFI_AP_DEF while the explicit setup window is open. Serve your form on GET /. */
esp_err_t knob_setup_register_http(httpd_handle_t server, const knob_setup *service);
/* Pass a complete bounded serial line without CR/LF. Returns an allocated newline-
   terminated reply, or NULL for unrelated/invalid frames. Free replies with free(). */
char *knob_setup_usb_line(const knob_setup *service, const char *line);
#ifdef __cplusplus
}
#endif
