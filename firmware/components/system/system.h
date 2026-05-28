#pragma once

#include <stdint.h>

typedef enum {
    STATE_BOOT,
    STATE_INIT,
    STATE_WIFI_CONNECTING,
    STATE_MQTT_CONNECTING,
    STATE_RUNNING,
    STATE_RECOVERING
} device_state_t;

void system_init(void);
device_state_t system_get_state(void);
void system_set_state(device_state_t state);
void system_notify_wifi_connected(void);
void system_notify_mqtt_connected(void);
