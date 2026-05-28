#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>
#include <esp_system.h>
#include <esp_log.h>
#include <esp_event.h>
#include <mqtt_client.h>

#include "system.h"

static const char *TAG = "mqtt";

#define MQTT_CONNECTED_BIT BIT0

static EventGroupHandle_t s_mqtt_event_group;
static esp_mqtt_client_handle_t s_mqtt_client;
static const char *s_device_id = CONFIG_DEVICE_ID;

static char s_telemetry_topic[64];
static char s_status_topic[64];
static char s_cmd_topic[64];

static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data)
{
    (void)handler_args;
    (void)base;
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;

    switch (event->event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT connected");
        xEventGroupSetBits(s_mqtt_event_group, MQTT_CONNECTED_BIT);
        system_notify_mqtt_connected();
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT disconnected");
        xEventGroupClearBits(s_mqtt_event_group, MQTT_CONNECTED_BIT);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT data: %.*s", event->data_len, event->data);
        break;
    default:
        ESP_LOGI(TAG, "MQTT event: %d", event->event_id);
        break;
    }
}

void mqtt_init(void)
{
    s_mqtt_event_group = xEventGroupCreate();

    snprintf(s_telemetry_topic, sizeof(s_telemetry_topic),
             "iot/devices/%s/telemetry", s_device_id);
    snprintf(s_status_topic, sizeof(s_status_topic),
             "iot/devices/%s/status", s_device_id);
    snprintf(s_cmd_topic, sizeof(s_cmd_topic),
             "iot/devices/%s/cmd", s_device_id);

    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = CONFIG_MQTT_BROKER_URL,
        .credentials.client_id = s_device_id,
    };

    s_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(s_mqtt_client, ESP_EVENT_ANY_ID,
                                   mqtt_event_handler, NULL);
    esp_mqtt_client_start(s_mqtt_client);

    xEventGroupWaitBits(s_mqtt_event_group, MQTT_CONNECTED_BIT,
                        pdFALSE, pdFALSE, portMAX_DELAY);
}

void mqtt_do_publish(const char *topic, const char *data, int len)
{
    esp_mqtt_client_publish(s_mqtt_client, topic, data, 0, 1, 0);
}

void mqtt_subscribe_cmd(void)
{
    esp_mqtt_client_subscribe(s_mqtt_client, s_cmd_topic, 1);
}

const char *mqtt_get_telemetry_topic(void)
{
    return s_telemetry_topic;
}

const char *mqtt_get_status_topic(void)
{
    return s_status_topic;
}
