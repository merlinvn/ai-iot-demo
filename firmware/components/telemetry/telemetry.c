#include <string.h>
#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_system.h>
#include <esp_log.h>
#include <esp_timer.h>

#include "mqtt.h"
#include "sensors.h"

static const char *TAG = "telemetry";

static void telemetry_publish(void)
{
    char payload[256];
    int64_t ts = esp_timer_get_time() / 1000;

    float temp, hum;
    sensors_read_all(&temp, &hum);
    float rssi = sensors_read_rssi();

    int len = snprintf(payload, sizeof(payload),
                       "{\"device_id\":\"%s\",\"timestamp\":%lld,\"metrics\":{\"temperature\":%.1f,\"humidity\":%.1f},\"rssi\":%.0f}",
                       CONFIG_DEVICE_ID, (long long)ts, temp, hum, rssi);

    mqtt_do_publish(mqtt_get_telemetry_topic(), payload, len);
    ESP_LOGI(TAG, "published: %.*s", len, payload);
}

static void telemetry_task(void *pvParameters)
{
    (void)pvParameters;

    vTaskDelay(pdMS_TO_TICKS(2000));

    while (1) {
        telemetry_publish();
        vTaskDelay(pdMS_TO_TICKS(CONFIG_MQTT_PUBLISH_INTERVAL_MS));
    }
}

void telemetry_init(void)
{
    xTaskCreate(telemetry_task, "telemetry_task",
                CONFIG_TELEMETRY_TASK_STACK_SIZE, NULL, 3, NULL);
}
