idf_component_register(SRCS "sleep_probe.c" INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_hw_support esp_system esp_timer freertos heap log)
