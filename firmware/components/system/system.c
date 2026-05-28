#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>
#include <esp_system.h>
#include <esp_log.h>
#include <esp_random.h>
#include <nvs_flash.h>
#include <string.h>
#include <driver/gpio.h>
#include <led_strip.h>
#include <led_strip_rmt.h>

#include "system.h"

static const char *TAG = "system";

static device_state_t s_state = STATE_BOOT;
static EventGroupHandle_t s_system_event_group;
static QueueHandle_t s_state_queue;

#define STATUS_LED_GPIO GPIO_NUM_15
#define WS2812_GPIO GPIO_NUM_8
#define WS2812_NUM_PIXELS 1

static led_strip_handle_t strip;

static void ws2812_init(void)
{
    led_strip_config_t strip_config = {
        .strip_gpio_num = WS2812_GPIO,
        .max_leds = WS2812_NUM_PIXELS,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    };
    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, /* 10MHz */
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &strip));
    /* Clear the WS2812 on boot */
    ESP_ERROR_CHECK(led_strip_set_pixel(strip, 0, 0, 0, 0));
    ESP_ERROR_CHECK(led_strip_refresh(strip));
}

static void status_led_init(void)
{
    /* Status LED on GPIO15 - active HIGH, 1 = ON */
    gpio_set_direction(STATUS_LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(STATUS_LED_GPIO, 1);
}

#define STATE_BIT_BOOT       (1 << STATE_BOOT)
#define STATE_BIT_INIT       (1 << STATE_INIT)
#define STATE_BIT_WIFI_OK    (1 << 6)
#define STATE_BIT_MQTT_OK    (1 << 7)

void system_set_state(device_state_t new_state)
{
    s_state = new_state;
    ESP_LOGI(TAG, "State transition -> %d", new_state);
}

device_state_t system_get_state(void)
{
    return s_state;
}

void system_notify_wifi_connected(void)
{
    xEventGroupSetBits(s_system_event_group, STATE_BIT_WIFI_OK);
}

void system_notify_mqtt_connected(void)
{
    xEventGroupSetBits(s_system_event_group, STATE_BIT_MQTT_OK);
}

static void system_task(void *pvParameters)
{
    (void)pvParameters;

    s_system_event_group = xEventGroupCreate();
    s_state_queue = xQueueCreate(1, sizeof(device_state_t));

    system_set_state(STATE_INIT);
    vTaskDelay(pdMS_TO_TICKS(100));

    system_set_state(STATE_WIFI_CONNECTING);

    xEventGroupWaitBits(s_system_event_group, STATE_BIT_WIFI_OK,
                        pdFALSE, pdFALSE, portMAX_DELAY);

    system_set_state(STATE_MQTT_CONNECTING);

    xEventGroupWaitBits(s_system_event_group, STATE_BIT_MQTT_OK,
                        pdFALSE, pdFALSE, portMAX_DELAY);

    system_set_state(STATE_RUNNING);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void system_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    status_led_init();
    ws2812_init();

    xTaskCreate(system_task, "system_task",
                CONFIG_SYSTEM_TASK_STACK_SIZE, NULL, 2, NULL);
}
