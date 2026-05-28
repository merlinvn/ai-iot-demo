idf_component_register(SRCS "main.c"
                       PRIV_REQUIRES system wifi mqtt_client telemetry sensors
                       INCLUDE_DIRS ".")
