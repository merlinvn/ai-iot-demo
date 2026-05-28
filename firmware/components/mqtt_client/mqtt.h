#pragma once

void mqtt_init(void);
void mqtt_do_publish(const char *topic, const char *data, int len);
void mqtt_subscribe_cmd(void);
const char *mqtt_get_telemetry_topic(void);
const char *mqtt_get_status_topic(void);
