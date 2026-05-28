# Post-Mortem — Phase 2 (LED Dimming & WS2812 Fix)

## Date: 2026-04-11

---

## Issue 1: ESP-IDF `idf.py` Command Not Found

**Symptom:** After sourcing `/home/neo/.espressif/tools/activate_idf_v6.0.sh`, `idf.py` was still "command not found".

**Root Cause:** The activation script sets `IDF_PYTHON_ENV_PATH=/home/neo/.espressif/tools/python/v6.0/venv` but `idf.py` resolves its Python environment by checking `IDF_PYTHON_ENV_PATH/python_env/idf<X>_py<X.X>_env/bin/python`. A symlink was missing.

**Fix:** Create symlink:
```bash
mkdir -p /home/neo/.espressif/python_env
ln -sf /home/neo/.espressif/tools/python/v6.0/venv /home/neo/.espressif/python_env/idf6.0_py3.13_env
```

**Lesson:** The `idf.py` tool manages its own Python venv path separate from the activated venv. Always check `idf.py version` after activation to confirm it resolves correctly.

---

## Issue 2: LEDC Component Name Wrong

**Symptom:** Build error — `esp_driver_ledc` not found.

**Root Cause:** In ESP-IDF v6.0, the LEDC driver component is named `esp_driver_ledc`, not `ledc_driver`.

**Fix:** In `components/system/CMakeLists.txt`:
```
PRIV_REQUIRES nvs_flash esp_driver_ledc esp_driver_gpio
```

---

## Issue 3: `GPIO_NUM_15` Undeclared

**Symptom:** Build error — `GPIO_NUM_15` identifier not found.

**Root Cause:** Missing `#include <driver/gpio.h>` in `system.c`.

**Fix:** Added `#include <driver/gpio.h>`.

---

## Issue 4: LED Pin Misidentification — WS2812 on GPIO8

**Symptom:** GPIO15 was tried (LEDC PWM, then plain GPIO) but the LED never dimmed. The "bright white" LED was always on.

**Root Cause:** The bright white LED was NOT GPIO15. It was the **WS2812 RGB LED on GPIO8**, which defaults to white when uninitialized. GPIO15 is the **status LED** (active HIGH). GPIO14 was also not it.

**Investigation:** User provided board pinout showing:
- GPIO8 = WS2812 RGB (bright white when uninitialized)
- GPIO15 = Status LED (active HIGH)
- GPIO14 = free (moved DHT11 here)

**Fix:**
1. Moved DHT11 from GPIO8 → GPIO14 in `sensors.c`
2. Initialized WS2812 on GPIO8 in `system.c` using `led_strip` component, cleared to black on boot
3. Set GPIO15 as simple GPIO output (active HIGH) for status LED

---

## Issue 5: `led_strip` API Errors

Multiple errors with the `espressif/led_strip` managed component v3.0.3:

### 5a: Wrong function name
```
ESP_ERROR_CHECK(led_strip_new_rmt(&strip_config, &rmt_config, &strip));
// Error: led_strip_new_rmt does not exist
```
**Fix:** Function is `led_strip_new_rmt_device()`.

### 5b: Wrong header path
```
#include <led_strip/led_strip_rmt.h>  // Not found
```
**Fix:** Include path is `led_strip_rmt.h` (the `include_dirs` in the component already adds `led_strip/` prefix).

### 5c: Wrong type for strip handle
```
static led_strip_t *strip;  // Wrong: led_strip_t is internal
led_strip_new_rmt_device(..., &strip);  // strip is already a pointer
```
**Fix:**
```c
static led_strip_handle_t strip;  // led_strip_handle_t is a typedef'd pointer
led_strip_new_rmt_device(&strip_config, &rmt_config, &strip);
```

### 5d: Wrong struct field name
```
led_strip_config_t {
    .led_pixel_format = LED_PIXEL_FORMAT_GRB,  // Wrong field
```
**Fix:**
```c
led_strip_config_t {
    .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
```

### 5e: Refresh parameter type mismatch
```
ESP_ERROR_CHECK(led_strip_refresh(strip));  // Error: expected led_strip_handle_t but arg was int *
```
**Fix:** Because `led_strip_handle_t` is already `struct led_strip_t *`, passing `&strip` (when strip is `led_strip_handle_t`) would pass `**`. Use `strip` directly:
```c
ESP_ERROR_CHECK(led_strip_refresh(strip));  // strip is already the pointer type
```

---

## Issue 6: Flash — Debug Must Be Stopped First on ESP32-C6

**Symptom:** esptool connection failed when trying to flash via RFC2217.

**Root Cause:** ESP32-C6 has combined JTAG+serial on the same USB interface. The workbench debug session was active, blocking serial access.

**Fix:** Stop debug before flashing:
```bash
curl -X POST http://10.10.50.45:8080/api/debug/stop \
  -H 'Content-Type: application/json' -d '{"slot":"SLOT1"}'
```

---

## Issue 7: Serial Output Not Available Immediately After Reset

**Symptom:** After `api/serial/reset`, the response output was empty or truncated.

**Root Cause:** ESP32-C6 JTAG reset takes several seconds to boot and produce serial output. The `api/serial/reset` captures boot output but the device may still be initializing.

**Fix:** Issue reset, then wait 5-8 seconds before polling output, or use `api/udplog` endpoint for logs over the network.

---

## Key Decisions Made

| Decision | Rationale |
|----------|-----------|
| WS2812 init on GPIO8, cleared at boot | Prevents bright white default state |
| DHT11 moved to GPIO14 | Frees GPIO8 for WS2812 |
| Status LED on GPIO15 as plain GPIO | Not LEDC PWM — simple on/off via GPIO |
| Active HIGH for GPIO15 status LED | User confirmed GPIO15 active HIGH from board docs |

---

## Files Changed

| File | Change |
|------|--------|
| `firmware/components/system/system.c` | WS2812 init, GPIO15 status LED |
| `firmware/components/system/CMakeLists.txt` | Added `led_strip` + `esp_driver_gpio` |
| `firmware/components/sensors/sensors.c` | DHT pin: GPIO8 → GPIO14 |
| `firmware/main/idf_component.yml` | Added `espressif/led_strip: ^3.0.3` |
| `CLAUDE.md` | Documented hardware pinout + LED control |
