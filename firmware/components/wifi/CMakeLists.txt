idf_component_register(SRCS "wifi.c"
                       PRIV_REQUIRES esp_wifi esp_event nvs_flash system
                       INCLUDE_DIRS ".")
