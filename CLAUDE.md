# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Single-repository IoT system: ESP32-C6 (ESP-IDF) sends telemetry over MQTT to a Raspberry Pi backend, which persists data and pushes realtime updates to a web dashboard.

---

## Repository Structure

```
iot-stack/
├── firmware/           # ESP32-C6 (ESP-IDF v5.x)
│   ├── main/           # app entry point + FreeRTOS tasks
│   ├── components/     # wifi, mqtt, telemetry, sensors, system
│   └── sdkconfig.defaults
├── backend/            # Node.js server
│   └── src/            # mqtt/, services/, db/, api/, ws/, app.js
├── mqtt/               # Mosquitto config
├── web/                # Dashboard frontend
├── infra/              # Raspberry Pi + workbench scripts
├── tools/              # CLI helpers (flash/test)
└── docker-compose.yml
```

---

## Build & Run Commands

### Firmware (ESP-IDF)

```bash
cd firmware
idf.py set-target esp32c6      # one-time target setup
idf.py build                   # compile
idf.py -p <PORT> flash monitor # flash + serial monitor
```

### Backend (Node.js)

```bash
cd backend
npm install
npm start                      # runs server (MQTT sub + REST + WebSocket)
```

### Docker Compose (Raspberry Pi at 10.10.50.45)

All services run on the Pi. From the repo root on the Pi:

```bash
docker compose up -d     # starts mqtt + backend + web
docker compose logs -f   # tail logs
docker compose down      # stop all services
```

MQTT broker: `mqtt://10.10.50.45:1883`

### Web Dashboard

```bash
cd web
# static hosting — serve via any HTTP server or backend serves /web
```

---

## Key Architecture Decisions

### ESP32-C6 Firmware Tasks

`system_task` → `wifi_task` → `mqtt_task` → `telemetry_task`

State machine: `BOOT → INIT → WIFI_CONNECTING → MQTT_CONNECTING → RUNNING → RECOVERING`

### MQTT Component

- Component dir renamed from `mqtt` → `mqtt_client` to avoid conflict with ESP-IDF's empty `components/mqtt` dir
- Header: `#include <mqtt_client.h>` from managed component `espressif__mqtt`
- API: `esp_mqtt_client_init()`, `esp_mqtt_client_register_event()` (handler signature: `void handler(void*, esp_event_base_t, int32_t, void*)`), `esp_mqtt_client_start()`, `esp_mqtt_client_publish()`, `esp_mqtt_client_subscribe()`
- Component dependency: `PRIV_REQUIRES mqtt system` in CMakeLists.txt
- Managed dependency: `espressif__mqtt: ^1.0.0` in `main/idf_component.yml`

### MQTT Topics

```
iot/devices/{device_id}/telemetry   # device publishes
iot/devices/{device_id}/status       # device status
iot/devices/{device_id}/cmd          # backend → device
```

### Telemetry Payload

```json
{
  "device_id": "c6-001",
  "timestamp": 1710000000,
  "metrics": { "temperature": 28.5, "humidity": 62.0 },
  "rssi": -60
}
```

### Hardware Pinout

| Signal | GPIO | Notes |
|--------|------|-------|
| DHT11 (temp/humidity sensor) | GPIO14 | Data pin, uses `esp-idf-lib/dht` |
| WS2812 RGB LED | GPIO8 | Programmable RGB, initialized in `system.c` and cleared on boot to prevent white flash |
| Status LED | GPIO15 | Active HIGH (gpio_set_level=1 turns it ON), simple GPIO output mode |

### LED Control

- **WS2812 RGB (GPIO8)**: Driven by `espressif/led_strip` managed component. Initialized in `ws2812_init()` using `led_strip_new_rmt_device()` and cleared on boot (`led_strip_set_pixel(strip, 0, 0, 0, 0)` + `led_strip_refresh()`). Without this, the WS2812 defaults to a bright white color on cold boot.
- **Status LED (GPIO15)**: Simple GPIO output (not LEDC PWM). `gpio_set_direction(GPIO15, GPIO_MODE_OUTPUT)` + `gpio_set_level(GPIO15, 1)` turns it ON. Active HIGH.

### Backend Ingestion Flow

ESP32 publishes → Mosquitto (Pi) → Backend subscribes → validate → SQLite → WebSocket push → Dashboard updates

---

## Workbench Flashing (ESP32-C6 on SLOT1)

Workbench at `http://10.10.50.45:8080` exposes SLOT1 at `rfc2217://10.10.50.45:4001`.

**Stop debug first** (C6 JTAG+serial share USB, must stop debug before flashing):
```bash
curl -X POST http://10.10.50.45:8080/api/debug/stop \
  -H 'Content-Type: application/json' -d '{"slot":"SLOT1"}'
```

**Build:**
```bash
. "/home/neo/.espressif/tools/activate_idf_v6.0.sh"
idf.py build
```

**Flash via RFC2217** (binaries stay on host):
```bash
python3 -m esptool --chip esp32c6 \
  --port "rfc2217://10.10.50.45:4001" \
  --before default-reset --after no-reset \
  write-flash --flash-mode dio --flash-size 4MB \
  0x0000 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/iot-demo.bin
```

**Reboot into new firmware:**
```bash
curl -X POST http://10.10.50.45:8080/api/serial/reset \
  -H 'Content-Type: application/json' -d '{"slot": "SLOT1"}'
```

### Build Environment

ESP-IDF v6.0 at `/home/neo/.espressif/v6.0/esp-idf`. Activate with:
```bash
. "/home/neo/.espressif/tools/activate_idf_v6.0.sh"
# idf.py is available after activation
```

---

## Testing Strategy

- **Firmware**: boot test, MQTT publish test, reconnect test
- **Backend**: MQTT ingest test, API test
- **E2E**: ESP → MQTT → DB → Web full path

## Definition of Done

- ESP32 sends stable telemetry
- Pi receives and stores data
- Dashboard shows realtime updates
- No crashes after 1–2 hours running
