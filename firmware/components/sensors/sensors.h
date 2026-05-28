#pragma once

void sensors_read_all(float *out_temp, float *out_hum);
float sensors_read_temperature(void);
float sensors_read_humidity(void);
float sensors_read_rssi(void);
