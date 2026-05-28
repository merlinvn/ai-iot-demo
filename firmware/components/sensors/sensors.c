#include "sensors.h"
#include <dht.h>

static const gpio_num_t DHT_PIN = GPIO_NUM_14;

void sensors_read_all(float *out_temp, float *out_hum)
{
    // Use integer data API - DHT11 returns humidity*10 and temperature*10 as integers
    // e.g. humidity=625 means 62.5%, temperature=244 means 24.4°C
    int16_t hum_int, temp_int;
    esp_err_t err = dht_read_data(DHT_TYPE_DHT11, DHT_PIN, &hum_int, &temp_int);
    if (err == ESP_OK) {
        *out_hum = hum_int / 10.0f;
        *out_temp = temp_int / 10.0f;
    } else {
        *out_temp = 0.0f;
        *out_hum = 0.0f;
    }
}

float sensors_read_temperature(void)
{
    float t, h;
    sensors_read_all(&t, &h);
    return t;
}

float sensors_read_humidity(void)
{
    float t, h;
    sensors_read_all(&t, &h);
    return h;
}

float sensors_read_rssi(void)
{
    return -50.0f;
}
