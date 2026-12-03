# Layer 1: Smart Home Firmware (`firmware/`)

PlatformIO multi-board workspace for the **4 ESP32 / ESP32-S3 nodes** running FreeRTOS, BLE GATT, ESP-NOW, Local HTTP/WebSocket, MQTT, OTA, and an LVGL touch panel.

---

## 1. Directory Structure

```text
firmware/
├── platformio.ini                 # 4 build environments: yolouno_s3, wroom_room, ble_env_node, lvgl_panel
├── include/
│   ├── ble_protocol.h             # BLE device name & GATT UUIDs (Service 0x181A)
│   └── espnow_protocol.h          # Shared packed 51-byte EspNowPacket contract
├── data/                          # LittleFS static web files for YoloUNO S3 (T07)
│   ├── index.html                 # Local control dashboard & live sensor chart
│   ├── config.html                # Captive-portal Wi-Fi & MQTT configuration page
│   └── saved.html                 # Configuration saved & LAN IP confirmation page
└── src/
    ├── ble_env_node/main.cpp      # Node 1: DHT11 + BLE GATT Server
    ├── wroom_room/main.cpp        # Node 2: BLE Client + Light sensor + Relay + Button + ESP-NOW
    ├── s3_hub/                    # Node 3: YoloUNO ESP32-S3 Central Hub
    │   ├── main.cpp               # FreeRTOS task bootstrap
    │   ├── hub_state.h / .cpp     # Shared SystemState, AppConfig (NVS), IPC queues/mutexes
    │   ├── task_espnow.h / .cpp   # ESP-NOW RX/TX between WROOM, LVGL Panel, and S3 Hub
    │   ├── task_network.h / .cpp  # Wi-Fi FSM, mDNS (yolouno.local), MQTT Client
    │   ├── task_webserver.h / .cpp# HTTP (:80), WebSocket (:81), Captive Portal DNS (:53)
    │   ├── task_neopixel.h / .cpp # Status RGB LED & 5s BOOT button factory reset
    │   └── task_ota.h / .cpp      # Background HTTP firmware OTA updater
    └── lvgl_panel/                # Node 4: 2.8" CYD Touch Display (N03)
        ├── lv_conf.h              # LVGL 8.4 configuration (Montserrat 12/14/16/20/24)
        ├── main.cpp               # TFT_eSPI + XPT2046 + ESP-NOW sync + local temp alert + NVS theme
        └── ui_panel.h / .cpp      # Dashboard UI, Info modal, Alert modal, 5 color themes
```

---

## 2. Node Specifications & Hardware Pinouts

### A. `ble_env_node` — Temperature & Humidity BLE Server (`src/ble_env_node/`)
* **Board:** ESP32 DevKit V1 (`esp32doit-devkit-v1`, NimBLE-Arduino + DHT).
* **Hardware Pins:**
  * `GPIO 4`: DHT11 data pin (`PIN_DHT`, sampled every `3000 ms`; set `USE_MOCK_SENSOR 1` for sensor-free simulation).
  * `GPIO 2`: Onboard status LED (`PIN_STATUS_LED`, blinks while advertising, pulses on BLE notify).
  * `GPIO 18`: Driven LOW (`PIN_OUT_LOW`).
* **FreeRTOS Tasks:** `TaskBleNotify` (prio 3), `TaskSensor` (prio 2), `TaskStatusLed` (prio 1).
* **BLE Contract (`include/ble_protocol.h`):**
  * Device Name: `SmartHome_BLE_Env`
  * Service UUID: `181A` (Environmental Sensing)
  * Characteristic UUID (`READ | NOTIFY`): `beb5483e-36e1-4688-b7f5-ea07361b26a8` (ASCII `"temp,hum"`, e.g. `"28.5,65.0"`).

### B. `wroom_room` — Bedroom Node (`src/wroom_room/`)
* **Board:** ESP32-WROOM (`esp32dev`, NimBLE-Arduino).
* **Hardware Pins:**
  * `GPIO 26`: Bed light Relay (`PIN_RELAY`).
  * `GPIO 27`: Physical push button (`PIN_BUTTON`, `FALLING` interrupt with debounce; turning the light ON manually cancels Away Mode).
  * `GPIO 34`: MH-Sensor analog light input (`PIN_LIGHT_AO`, 12-bit ADC mapped to `0–1000 lux`; supports `MOCK_LIGHT_SENSOR 1`).
* **FreeRTOS Tasks:** `TaskButtonRelay` (Core 1, prio 1), `TaskEspNow` (Core 1, prio 2), `TaskBleClient` (Core 0, prio 1).
* **Behavior:** Connects to `SmartHome_BLE_Env`, forwards telemetry over ESP-NOW every `3000 ms` (or immediately on button press), and runs `huntS3Channel()` across channels `1–13` after 3 consecutive ESP-NOW ACK failures.

### C. `yolouno_s3` — Central ESP32-S3 Hub (`src/s3_hub/`)
* **Board:** ESP32-S3 (`esp32-s3-devkitc-1`, LittleFS, PubSubClient, ArduinoJson, Adafruit NeoPixel, WebSockets).
* **Hardware Pins:**
  * `GPIO 48`: Built-in NeoPixel RGB status LED (`NEO_PIN`).
  * `GPIO 0`: `BOOT` button (`PIN_BOOT_BTN`) — hold for **5 seconds** to erase NVS Wi-Fi/MQTT settings and reboot (Factory Reset).
* **FreeRTOS Tasks:** `TaskEspNow` (Core 1, prio 3), `TaskWebServer` (Core 1, prio 2), `TaskNeoPixelAndBootBtn` (Core 1, prio 1), `TaskNetworkMqtt` (Core 0, prio 1), plus `TaskOtaWorker` when OTA runs.
* **NeoPixel Network States:**
  * **Red (`NET_INIT`):** Booting / connecting to Wi-Fi.
  * **Green (`NET_ONLINE`):** Wi-Fi connected + Local MQTT Broker connected.
  * **Purple (`NET_MQTT_OFFLINE_LAN`):** Wi-Fi LAN active, Local MQTT Broker offline.
  * **Blue (`NET_WIFI_OFFLINE_AP`):** Wi-Fi disconnected/unconfigured — hosting fallback SoftAP **`YoloUNO_Offline`** (password `12345678`, channel `1`, Captive Portal at `192.168.4.1`).
  * **Blinking Amber:** Firmware OTA update in progress.
* **Local Web Server & API (T07):**
  * `GET /`, `GET /config`, `GET /api/status`, `GET /api/config`, `GET /api/scan`, `GET /api/prov_status`, `ANY /api/toggle`, `ANY /api/away`, `POST /save`, `POST /reset`, WebSocket on `:81`, mDNS at `http://yolouno.local/`.
* **Local MQTT Topics (port `1883`):**
  * Publish: `smarthome/bedroom/telemetry`, `smarthome/hub/status` (with LWT).
  * Subscribe: `smarthome/cmd/switch`, `smarthome/cmd/mode`, `smarthome/ai/alert`.

### D. `lvgl_panel` — 2.8" CYD Touch Panel (`src/lvgl_panel/`)
* **Board:** ESP32-2432S028R (`esp32dev`, LVGL 8.4.0, TFT_eSPI 2.5.43, XPT2046_Touchscreen).
* **Display & Touch Pins:**
  * TFT (HSPI): `MISO=12`, `MOSI=13`, `SCLK=14`, `CS=15`, `DC=2`, `RST=-1`, `BL=21` (`320x240`, landscape rotation `1`).
  * Touch (XPT2046): `IRQ=36`, `MOSI=32`, `MISO=39`, `CLK=25`, `CS=33`.
* **Features:**
  * Bidirectional ESP-NOW control (`BED LIGHT`, `AWAY MODE`) and sensor display (`TEMP °C`, `HUMI %`, `LIGHT lux`, `ESP-NOW` & `BLE (C3)` pills).
  * Auto-scans channels `1–13` on boot/timeout and syncs exact Hub Wi-Fi channel & SSID from `MSG_STATE_SYNC`.
  * **INFO Modal:** Displays MQTT state, Wi-Fi SSID & Channel, Panel MAC, Hub MAC, and `Last Data` age.
  * **5 Color Themes (`Preferences` NVS):** Cycle via `INFO` → `THEME: ...` (`DARK`, `LIGHT`, `ROSE`, `CYAN`, `PEACH`).
  * **Alerts:** Shows `FIRE`, `INTRUSION`, and `HIGH TEMPERATURE` popups from MQTT (`ALERT_NONE` closes popup), plus local overheat alert (`TEMP_ALERT_THRESHOLD_C = 30.0 °C`, hysteresis clear `<= 29.0 °C`).

---

## 4. Shared ESP-NOW Protocol (`include/espnow_protocol.h`)

All ESP-NOW frames between `NODE_S3_HUB` (`1`), `NODE_WROOM_ROOM` (`2`), and `NODE_LVGL_PANEL` (`3`) use the packed **51-byte** `EspNowPacket` struct:
* `msg_type`: `MSG_TELEMETRY (1)`, `MSG_COMMAND (2)`, `MSG_STATE_SYNC (3)`, `MSG_ALERT (4)`.
* `alert_code`: `ALERT_NONE (0)`, `ALERT_INTRUSION (1)`, `ALERT_FIRE (2)`, `ALERT_TEMP_HIGH (3)`, `ALERT_GATEWAY_OFFLINE (4)` (used in `TX_SYNC_LVGL` to signal MQTT offline without expanding the packet).

---

## 5. Build & Upload (PlatformIO)

Run from `firmware/` (or use the PlatformIO sidebar in VS Code):

```powershell
# Build all 4 environments
pio run

# Upload LittleFS web assets to YoloUNO S3 (required at least once, or whenever firmware/data/ changes)
pio run -e yolouno_s3 -t uploadfs

# Build & flash each board (add --upload-port COMx if multiple boards are connected)
pio run -e yolouno_s3 -t upload
pio run -e wroom_room -t upload
pio run -e ble_env_node -t upload
pio run -e lvgl_panel -t upload

# Open Serial Monitor (115200 baud)
pio device monitor -b 115200
```

> **Important:** Verify `S3_HUB_MAC` in [src/wroom_room/main.cpp](src/wroom_room/main.cpp) and [src/lvgl_panel/main.cpp](src/lvgl_panel/main.cpp) matches the MAC printed by YoloUNO S3 at boot (`[QUAN TRONG] Copy MAC nay dan vao WROOM: ...`).
