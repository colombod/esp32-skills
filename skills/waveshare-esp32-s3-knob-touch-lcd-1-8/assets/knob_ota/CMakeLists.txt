idf_component_register(SRCS "knob_ota.c" "https.c" INCLUDE_DIRS "include"
                       REQUIRES app_update nvs_flash mbedtls esp_http_client)
