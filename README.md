# IoT Demo

ESP32-C6 sends telemetry over MQTT to a Raspberry Pi backend, which persists data and pushes realtime updates to a web dashboard.

## Architecture

```
ESP32-C6 (firmware) --> Mosquitto (MQTT broker on Pi) --> Node.js backend --> SQLite + WebSocket --> Dashboard
```

## Repository Structure

```
iot-demo/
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

## Hardware

| Signal       | GPIO | Notes                          |
|--------------|------|--------------------------------|
| DHT11        | 14   | Temperature/humidity sensor    |
| WS2812 RGB   | 8    | Programmable RGB LED           |
| Status LED   | 15   | Active HIGH                    |

## Firmware

**Build:**
```bash
cd firmware
idf.py set-target esp32c6
idf.py build
```

**Flash & Monitor:**
```bash
idf.py -p <PORT> flash monitor
```

**State machine:** `BOOT → INIT → WIFI_CONNECTING → MQTT_CONNECTING → RUNNING → RECOVERING`

## Backend

```bash
cd backend
npm install
npm start
```

Runs MQTT subscriber, REST API, and WebSocket server.

## Docker Compose (Raspberry Pi at 10.10.50.45)

```bash
docker compose up -d
docker compose logs -f
docker compose down
```

MQTT broker: `mqtt://10.10.50.45:1883`

## MQTT Topics

| Topic                              | Direction         |
|------------------------------------|-------------------|
| `iot/devices/{device_id}/telemetry`| device → backend  |
| `iot/devices/{device_id}/status`   | device → backend  |
| `iot/devices/{device_id}/cmd`      | backend → device  |

## Telemetry Payload

```json
{
  "device_id": "c6-001",
  "timestamp": 1710000000,
  "metrics": { "temperature": 28.5, "humidity": 62.0 },
  "rssi": -60
}
```

## Workbench Flashing

Workbench at `http://10.10.50.45:8080` exposes SLOT1 at `rfc2217://10.10.50.45:4001`.

```bash
# Stop debug first (JTAG+serial share USB)
curl -X POST http://10.10.50.45:8080/api/debug/stop \
  -H 'Content-Type: application/json' -d '{"slot":"SLOT1"}'

# Build
. "/home/neo/.espressif/tools/activate_idf_v6.0.sh"
idf.py build

# Flash via RFC2217
python3 -m esptool --chip esp32c6 \
  --port "rfc2217://10.10.50.45:4001" \
  --before default-reset --after no-reset \
  write-flash --flash-mode dio --flash-size 4MB \
  0x0000 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0x10000 build/iot-demo.bin

# Reboot
curl -X POST http://10.10.50.45:8080/api/serial/reset \
  -H 'Content-Type: application/json' -d '{"slot": "SLOT1"}'
```
