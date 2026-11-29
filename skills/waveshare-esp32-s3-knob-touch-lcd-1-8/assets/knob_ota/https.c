#include <stdlib.h>
#include <string.h>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "knob_ota.h"

// Call from a worker after the exact offer is approved. The UI owns restart.
esp_err_t knob_ota_download(const char *url, const knob_ota_offer *offer) {
    if (!url || strncmp(url, "https://", 8) || !offer || !offer->bytes) return ESP_ERR_INVALID_ARG;
    const esp_http_client_config_t config = {
        .url = url, .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 12000, .disable_auto_redirect = true,
    };
    esp_http_client_handle_t http = esp_http_client_init(&config);
    if (!http) return ESP_ERR_NO_MEM;
    esp_err_t err = ESP_FAIL;
    knob_ota_writer *w = NULL;
    uint8_t *chunk = malloc(4096);
    if (!chunk) { err = ESP_ERR_NO_MEM; goto done; }
    for (int hop = 0; hop <= 5; ++hop) {
        if (esp_http_client_get_transport_type(http) != HTTP_TRANSPORT_OVER_SSL) goto done;
        if (esp_http_client_open(http, 0) != ESP_OK) goto done;
        int64_t length = esp_http_client_fetch_headers(http);
        int status = esp_http_client_get_status_code(http);
        if (length < 0) goto done;
        if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
            if (hop == 5 || esp_http_client_set_redirection(http) != ESP_OK) goto done;
            esp_http_client_close(http);
            continue;
        }
        if (status != 200 || (length > 0 && (uint64_t)length != offer->bytes)) goto done;
        err = knob_ota_begin(offer, &w);
        if (err != ESP_OK) goto done;
        size_t received = 0;
        while (received < offer->bytes) {
            int n = esp_http_client_read(http, (char *)chunk, 4096);
            if (n <= 0) { err = ESP_FAIL; goto done; }
            err = knob_ota_write(w, chunk, n);
            if (err != ESP_OK) goto done;
            received += n;
        }
        if (!esp_http_client_is_complete_data_received(http)) {
            // Consume the final chunk terminator, or reject extra payload / an incomplete body.
            char extra;
            if (esp_http_client_read(http, &extra, 1) != 0 || !esp_http_client_is_complete_data_received(http)) {
                err = ESP_ERR_INVALID_SIZE;
                goto done;
            }
        }
        err = knob_ota_finish(&w);
        break;
    }
done:
    knob_ota_abort(&w);
    esp_http_client_cleanup(http);
    free(chunk);
    return err;
}
