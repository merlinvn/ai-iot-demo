# 📘 FSD — IoT System (Single Repository)

---

# 1. 🧭 Product Overview

## 🎯 Objective

Xây dựng một hệ thống IoT end-to-end:

* ESP32-C6 (ESP-IDF) gửi telemetry
* Raspberry Pi chạy MQTT + backend
* Dashboard realtime hiển thị dữ liệu
* Tất cả nằm trong **một repo duy nhất**

---

## 🚀 Key Capabilities

* Device telemetry (real-time)
* MQTT ingestion
* Data persistence
* Realtime dashboard
* Device health monitoring
* Local-first (chạy full trên Pi)

---

## ❌ Out of Scope (v1)

* Cloud deployment
* Multi-user auth
* OTA production-grade
* Mobile app

---

# 2. 🧱 Monorepo Architecture

```text
iot-stack/
│
├── firmware/              # ESP32-C6 (ESP-IDF)
│   ├── main/
│   ├── components/
│   └── sdkconfig.defaults
│
├── backend/               # Node.js / Python server
│   ├── src/
│   └── package.json
│
├── mqtt/                  # Mosquitto config
│   └── mosquitto.conf
│
├── web/                   # Dashboard frontend
│   ├── src/
│   └── index.html
│
├── infra/                 # Raspberry Pi + workbench scripts
│   ├── workbench/
│   ├── docker/
│   └── scripts/
│
├── docs/                  # FSD + contracts + test evidence
│
├── tools/                 # CLI helpers (flash/test)
│
└── docker-compose.yml
```

---

# 3. 🏗️ System Architecture

```text
[ESP32-C6 Firmware]
   ↓ WiFi
[MQTT Broker - Pi]
   ↓
[Backend Service]
   ├─ DB (SQLite)
   ├─ WebSocket
   ↓
[Web Dashboard]
```

---

## 🔁 Data Flow

1. ESP32 publish telemetry → MQTT
2. Backend subscribe → parse → store
3. Backend emit → WebSocket
4. Web update chart realtime

---

# 4. 🧠 Software Architecture

## 4.1 Firmware Layer

```text
firmware/
├── main/
├── components/
│   ├── wifi/
│   ├── mqtt/
│   ├── telemetry/
│   ├── sensors/
│   └── system/
```

### Responsibilities

* WiFi connection
* MQTT publish
* Sensor read
* State machine
* Logging

---

## 4.2 Backend Layer

```text
backend/src/
├── mqtt/
├── services/
├── db/
├── api/
├── ws/
└── app.js
```

### Responsibilities

* MQTT ingestion
* Data validation
* Persistence
* REST API
* WebSocket push

---

## 4.3 Web Layer

```text
web/src/
├── components/
├── charts/
├── pages/
└── app.js
```

### Responsibilities

* Dashboard UI
* Realtime chart
* Device status

---

# 5. 🔌 Firmware Architecture (ESP32-C6)

## 5.1 Tasks

* `system_task`
* `wifi_task`
* `mqtt_task`
* `telemetry_task`

---

## 5.2 State Machine

```text
BOOT
 → INIT
 → WIFI_CONNECTING
 → MQTT_CONNECTING
 → RUNNING
 → RECOVERING
```

---

## 5.3 Telemetry Format

```json
{
  "device_id": "c6-001",
  "timestamp": 1710000000,
  "metrics": {
    "temperature": 28.5
  },
  "rssi": -60
}
```

---

## 5.4 MQTT Topics

```text
iot/devices/{device_id}/telemetry
iot/devices/{device_id}/status
iot/devices/{device_id}/cmd
```

---

# 6. 🧮 Data Model

## Devices

* device_id
* last_seen
* status

## Telemetry

* id
* device_id
* ts
* metric
* value

---

# 7. 🌐 API Specification

## REST

```
GET /devices
GET /devices/:id
GET /devices/:id/telemetry
```

---

## WebSocket Events

```
telemetry_update
device_status
```

---

# 8. 📊 Dashboard Spec

## Views

* Device list
* Device detail
* Realtime chart

---

## Chart Behavior

* Live update
* Sliding window (5 min)
* Auto reconnect

---

# 9. 🧪 Testing Strategy

## Firmware

* Boot test
* MQTT publish test
* Reconnect test

## Backend

* MQTT ingest test
* API test

## E2E

* ESP → MQTT → DB → Web

---

# 10. ⚙️ Infrastructure (Raspberry Pi)

## Services

* Mosquitto (MQTT)
* Backend server
* Web server
* ESP32 Workbench

---

## docker-compose (optional)

```yaml
services:
  mqtt:
  backend:
  web:
```

---

# 11. 🧠 Development Workflow

## 🔁 Loop chuẩn

```text
Claude Code → Generate code
↓
Build (ESP-IDF / Node)
↓
Flash (Workbench)
↓
Test (auto/manual)
↓
Log + evidence
```

---

## 📌 Rules

* Mỗi task có contract
* Không sửa ngoài scope
* Luôn có test evidence

---

# 12. 🚧 Implementation Plan

## Phase 1

* ESP-IDF setup
* Hello world
* Workbench flash/test

---

## Phase 2

* Firmware skeleton
* Backend basic
* MQTT pipeline

---

## Phase 3

* Telemetry + DB
* Web dashboard

---

## Phase 4

* Realtime chart
* Stability

---

# 13. 🔐 Security & Reliability

## Firmware

* reconnect logic
* watchdog

## Backend

* validate payload
* error logging

---

# 14. 📦 Definition of Done

* ESP32 gửi data ổn định
* Pi nhận và lưu
* Dashboard hiển thị realtime
* Không crash sau 1–2h chạy

---

# 15. 💡 Ưu điểm của single-repo

👉 Với workflow của bạn:

* Claude Code dễ hiểu context toàn hệ thống
* Debug xuyên stack (firmware → backend → UI)
* Dễ test end-to-end
* Dễ automation bằng workbench

---

# 🔥 Kết luận

Bản FSD này tối ưu cho:

* **AI-driven development**
* **Local-first IoT stack**
* **Raspberry Pi làm control tower**
