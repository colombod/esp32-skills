idf_component_register(SRCS "ota_candidate.c" INCLUDE_DIRS "."
                       PRIV_REQUIRES app_update esp_app_format esp_partition nvs_flash log)
