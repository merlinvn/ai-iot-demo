idf_component_register(SRCS "telemetry.c"
                       PRIV_REQUIRES esp_timer mqtt_client system sensors
                       INCLUDE_DIRS ".")
