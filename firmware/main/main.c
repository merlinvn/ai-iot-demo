#include <esp_log.h>
#include <esp_system.h>

#include "system.h"
#include "wifi.h"
#include "mqtt.h"
#include "telemetry.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "IoT Demo starting...");

    system_init();

    wifi_init();
    mqtt_init();
    mqtt_subscribe_cmd();
    telemetry_init();

    ESP_LOGI(TAG, "IoT Demo ready");
}
