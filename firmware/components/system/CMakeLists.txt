idf_component_register(SRCS "system.c"
                       PRIV_REQUIRES nvs_flash esp_driver_gpio led_strip
                       INCLUDE_DIRS ".")
