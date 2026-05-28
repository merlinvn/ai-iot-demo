idf_component_register(SRCS "sensors.c"
                       PRIV_REQUIRES esp_driver_gpio dht
                       INCLUDE_DIRS ".")
