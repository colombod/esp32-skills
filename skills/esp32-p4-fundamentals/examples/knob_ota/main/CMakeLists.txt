idf_component_register(SRCS "updater.c" INCLUDE_DIRS "."
    PRIV_REQUIRES knob_board knob_wireless esp_wifi esp_netif esp_event nvs_flash esp_https_ota esp_http_client bootloader_support app_update esp_app_format esp_partition
    EMBED_TXTFILES "server.crt")
