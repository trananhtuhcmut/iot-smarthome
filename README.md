# Autonomous Smart Home & Cloud Sync IoT System

A 3-layer **Local-First** Smart Home & Security IoT system built on **ESP32 / ESP32-S3 nodes (Layer 1)**, a **Local IoT Gateway (PC + GPU, Layer 2)**, and the **CoreIOT Cloud platform (Layer 3)**. When Internet connectivity drops, all sensors, switches, touch panel controls, LAN Web UI, and Edge AI continue operating normally; telemetry is buffered locally in SQLite and automatically synced back to CoreIOT once Internet access is restored.

---

## Layer 1: Embedded Hardware, Wireless Mesh & Touch Panel (`firmware/`)

### 1. Directory Structure (`firmware/`)

```text
firmware/
├── platformio.ini              # PlatformIO build/upload config for 4 boards (yolouno_s3,        wroom_room, ble_env_node, lvgl_panel)
├── include/
│   ├── ble_protocol.h          # BLE GATT device name & UUIDs (Service 0x181A)
│   └── espnow_protocol.h       # Shared ESP-NOW packet contract (EspNowPacket, 51 bytes)
├── data/                       # Local Web UI (T07) flashed to YoloUNO S3 LittleFS
│   ├── index.html              # Control dashboard, network status & live sensor charts
│   ├── config.html             # 2.4GHz Wi-Fi & MQTT Broker configuration page
│   └── saved.html              # Configuration confirmation & assigned LAN IP page
└── src/
    ├── ble_env_node/main.cpp   # DHT11 sensor node broadcasting BLE GATT Server (FreeRTOS)
    ├── wroom_room/main.cpp     # Bedroom node: BLE Client + Light sensor + Relay + Button + ESP-NOW
    ├── s3_hub/                 # YoloUNO ESP32-S3 Hub: ESP-NOW, WebServer/WS, MQTT, NeoPixel, OTA
    └── lvgl_panel/             # 2.8" CYD Touch Panel (LVGL 8.4 + TFT_eSPI + XPT2046 + ESP-NOW)
```

---

### 2. Four-Board Architecture & Wireless Communication (FreeRTOS)

1. **`ble_env_node` (ESP32 + DHT11 — BLE Server):**
   - Reads temperature and humidity from **DHT11** on `GPIO 4` every `3s` (supports `USE_MOCK_SENSOR` for hardware-free simulation; status LED on `GPIO 2`).
   - Advertises a **BLE GATT Server** named `SmartHome_BLE_Env` (`Service 0x181A`, `Characteristic beb5483e-36e1-4688-b7f5-ea07361b26a8`) sending ASCII `"temp,hum"` payloads.

2. **`wroom_room` (ESP32-WROOM — Room Node):**
   - Connects as a BLE Client to `SmartHome_BLE_Env`, reads the **MH-Sensor** light sensor (`GPIO 34`, mapped to `0–1000 lux`), controls the **Relay** (`GPIO 26`), and handles a **physical push button** via external interrupt (`GPIO 27`, automatically cancels Away Mode on manual turn-on).
   - Sends `MSG_TELEMETRY` over **ESP-NOW** to the S3 Hub every `3s` (or immediately on button press) and auto-scans channels `1–13` after 3 consecutive ACK failures (`huntS3Channel()`).

3. **`yolouno_s3` (YoloUNO ESP32-S3 — Central Hub):**
   - Runs concurrent **FreeRTOS** tasks: `TaskEspNow`, `TaskWebServer`, `TaskNetworkMqtt`, and `TaskNeoPixelAndBootBtn`.
   - Communicates bidirectionally via **ESP-NOW** with `wroom_room` and `lvgl_panel` (detects WROOM offline timeout after `> 10s`).
   - **Local WebServer + WebSocket (T07):** Accessible at `http://yolouno.local/` or LAN IP (`HTTP :80` / `WS :81`), with a Captive Portal `/config` page. When Wi-Fi is unconfigured or disconnected, starts SoftAP **`YoloUNO_Offline`** (password `12345678`, channel `1`).
   - **NeoPixel RGB (`GPIO 48`) & BOOT Button (`GPIO 0`):** Red (`NET_INIT`), Green (`NET_ONLINE`: Wi-Fi + MQTT), Purple (`NET_MQTT_OFFLINE_LAN`: LAN only), Blue (`NET_WIFI_OFFLINE_AP`), Blinking Amber (OTA); hold `BOOT` for **5 seconds** to erase NVS configuration (Factory Reset).
   - **Local MQTT (5 Topics):** Publishes `smarthome/bedroom/telemetry` and `smarthome/hub/status`; subscribes to `smarthome/cmd/switch`, `smarthome/cmd/mode`, and `smarthome/ai/alert`.

4. **`lvgl_panel` (ESP32-2432S028 CYD 2.8" — Touch Panel N03):**
   - Communicates over **ESP-NOW** with the S3 Hub (auto-scans channels `1–13` and syncs the exact Wi-Fi channel & SSID from the Hub).
   - Displays temperature (`°C`), humidity (`%`), light (`lux`), `ESP-NOW` & `BLE (C3)` link pills, `BED LIGHT` & `AWAY MODE` switches, `INFO` modal (MQTT status, Wi-Fi/CH, Panel/Hub MACs, Last Data), **5 selectable Themes** (`DARK`, `LIGHT`, `ROSE`, `CYAN`, `PEACH` persisted in NVS), and **Alert** popups (from MQTT or local overheat threshold `>= 30.0 °C`).

---

### 3. Build & Flash Firmware (PlatformIO)

Open a terminal in `firmware/` (or use PlatformIO Project Tasks in VS Code):

```powershell
# 1. Upload LittleFS HTML files to YoloUNO S3 (required once for T07 Web UI)
pio run -e yolouno_s3 -t uploadfs

# 2. Build & upload firmware for each board
pio run -e yolouno_s3 -t upload
pio run -e wroom_room -t upload
pio run -e ble_env_node -t upload
pio run -e lvgl_panel -t upload
```

> **MAC Configuration Note:** `S3_HUB_MAC` in [wroom_room/main.cpp](firmware/src/wroom_room/main.cpp) and [lvgl_panel/main.cpp](firmware/src/lvgl_panel/main.cpp) must match the Wi-Fi MAC address printed on the YoloUNO S3 Serial Monitor at boot.

---

## Layer 2: Local IoT Gateway, LAN Web UI & Edge AI (`gateway/`)

### 1. Directory Structure (`gateway/`)

```text
gateway/
├── mosquitto/
│   └── mosquitto.conf          # Mosquitto MQTT Broker config open on LAN (0.0.0.0:1883)
├── core/
│   ├── offline_db.py           # SQLite offline buffer queue (WAL mode, FIFO) during Internet outages
│   └── gateway_core.py         # Bidirectional bridge: Local MQTT <-> CoreIOT Gateway API (T08, T15)
├── web_ui/
│   ├── server.py               # FastAPI + WebSocket + REST API control backend (T10)
│   └── static/index.html       # Pure offline Local LAN dashboard (Zero-CDN)
├── edge_ai/
│   ├── ai_worker.py            # GPU-accelerated Person + Fire/Smoke detector + MJPEG stream (T09, N04)
│   ├── train_fire.py           # Transfer learning script to train YOLO11n fire detection on GPU
│   ├── benchmark_ai.py         # CPU vs GPU inference benchmark (FPS, latency in ms)
│   └── weights/fire_best.pt    # Trained fire/smoke detection model weights
├── mock_tools/
│   └── mock_s3_hub.py          # ESP32-S3 (YoloUNO) simulator for hardware-free testing
├── start_gateway.ps1           # One-click launch script for all Layer 2 services
├── .env.example                # Environment variable template
├── requirements.txt            # Core dependencies (Gateway Core & LAN Web UI)
└── requirements-ai.txt         # Edge AI dependencies (Ultralytics YOLO, OpenCV, NVML)
```

---

### 2. System Requirements

* **OS:** Windows 10/11 (64-bit).
* **Python:** `3.10` – `3.12` (added to `PATH`).
* **MQTT Broker:** [Eclipse Mosquitto](https://mosquitto.org/download/) installed at default path `C:\Program Files\mosquitto`.
* **GPU (recommended for N04):** NVIDIA GPU with CUDA support (tested on **RTX 4050 Laptop GPU 6GB VRAM** with PyTorch `cu124`). Systems without a GPU can run with `AI_DEVICE=cpu`.

---

### 3. Installation

#### Step 1: Install Python Packages
Open PowerShell in `gateway/` and run:

```powershell
# 1. Install core dependencies for Gateway Core & LAN Web UI
pip install -r requirements.txt

# 2. (Only on machines running Edge AI) Install CUDA PyTorch first, then AI packages
pip install torch torchvision --index-url https://download.pytorch.org/whl/cu124
pip install -r requirements-ai.txt
```

Verify CUDA GPU detection:

```powershell
python -c "import torch; print('CUDA:', torch.cuda.is_available(), '| GPU:', torch.cuda.get_device_name(0) if torch.cuda.is_available() else 'CPU')"
```

#### Step 2: Stop Default Mosquitto Service & Open Windows Firewall
1. Press `Win + R` → run `services.msc` → locate **Mosquitto Broker** → click **Stop** and set Startup type to **Manual** (prevents port `1883` conflicts with the project's LAN broker config).
2. Open PowerShell as **Administrator** and allow 3 TCP ports for ESP32 boards and LAN clients:

```powershell
New-NetFirewallRule -DisplayName "Mosquitto MQTT Broker 1883" -Direction Inbound -Protocol TCP -LocalPort 1883 -Action Allow
New-NetFirewallRule -DisplayName "SmartHome LAN Web UI 8000" -Direction Inbound -Protocol TCP -LocalPort 8000 -Action Allow
New-NetFirewallRule -DisplayName "SmartHome Edge AI MJPEG 8001" -Direction Inbound -Protocol TCP -LocalPort 8001 -Action Allow
```

#### Step 3: Create `.env` Configuration
In `gateway/`, copy the template to `.env`:

```powershell
copy .env.example .env
```

Edit `gateway/.env` and configure:
* `COREIOT_TOKEN`: Access Token of your **Gateway** device on CoreIOT (keep default to test offline SQLite buffering).
* `CAMERA_SOURCE`: `0` (laptop webcam), IP camera URL, or `.mp4` video path.
* `AI_DEVICE`: `cuda` (NVIDIA GPU) or `cpu`.
* `FIRE_MODEL_PATH`: `weights/fire_best.pt` (leave empty for person-only detection).

---

### 4. Running Layer 2

#### Option 1: Quick 1-Click Launch (Recommended)
Open PowerShell in `gateway/`:

```powershell
# Run with real ESP32-S3 (YoloUNO) hardware
.\start_gateway.ps1

# Or include the simulated ESP32-S3 node for standalone testing
.\start_gateway.ps1 -WithMock
```

#### Option 2: Launch Services Manually (4 PowerShell windows in `gateway/`)
1. **Mosquitto MQTT Broker:**
   ```powershell
   & "C:\Program Files\mosquitto\mosquitto.exe" -c .\mosquitto\mosquitto.conf -v
   ```
2. **Local IoT Gateway Core (T08 + T15):**
   ```powershell
   python .\core\gateway_core.py
   ```
3. **Local LAN Web UI (T10):**
   ```powershell
   python .\web_ui\server.py
   ```
4. **Edge AI GPU Worker (T09 + N04):**
   ```powershell
   python .\edge_ai\ai_worker.py
   ```

#### Accessing the Web UI & Connecting Hardware
* **On the Gateway PC:** Open [http://127.0.0.1:8000](http://127.0.0.1:8000).
* **On phones / other LAN devices:** Run `ipconfig` on the PC to find its `IPv4 Address` (e.g. `192.168.1.15`), then open `http://192.168.1.15:8000`.
* **Connecting ESP32-S3 (YoloUNO):** Connect the PC and board to the same **2.4GHz** Wi-Fi network, and enter the PC's `IPv4 Address` as the MQTT Broker IP in the board's `/config` page (port `1883`).

---

### 5. Testing & Benchmarking

* **Offline Buffering Test (T08 + T15):** Disconnect the Internet while keeping the local LAN active. Local light controls and AI alerts continue working normally while the SQLite queue counter increases on the LAN Web UI. When Internet returns, `gateway_core.py` automatically flushes queued records in FIFO order to `v1/gateway/telemetry`, restoring historical charts on CoreIOT.
* **CPU vs GPU AI Benchmark (N04):**
  ```powershell
  python .\edge_ai\benchmark_ai.py
  ```
* **Retrain Fire/Smoke Model (optional):** Extract a YOLO-format dataset into `gateway/edge_ai/datasets/fire_smoke/` and run:
  ```powershell
  python .\edge_ai\train_fire.py
  ```

---

## Layer 3: CoreIOT Cloud Dashboard, RuleChain, Alert & OTA (`coreiot_configs/`)

### 1. Directory Structure (`coreiot_configs/`)

```text
coreiot_configs/
├── smarthome_dashboard.json    # Exported CoreIOT remote monitoring & control Dashboard (T11)
├── root_rule_chain.json        # Root Rule Chain: device routing, automation & alerts (T12, T13)
├── test_coreiot_mock.py        # Standalone Python Gateway simulator for Dashboard/RPC/OTA testing
├── yolouno_v1.4.0.bin          # Sample firmware binary for CoreIOT OTA testing (T14)
└── README.md                   # Public Dashboard URL & sample Gateway Access Token
```

---

### 2. Multi-Device Gateway API Mapping (T15)

`gateway_core.py` connects to `app.coreiot.io:1883` via the **CoreIOT MQTT Gateway API** (authenticating with `COREIOT_TOKEN` from `gateway/.env`), registers sub-devices on `v1/gateway/connect`, and publishes millisecond-timestamped telemetry to `v1/gateway/telemetry`:

| CoreIOT Device Name | Telemetry Keys | Inbound RPC (`v1/gateway/rpc`) |
|---|---|---|
| `Bedroom_Node` | `espnow_online`, `light`, `sw1_bed_light` | `setSwitch` (`{"switch": "sw1_bed_light", "state": true/false}`) |
| `BLE_Env_Sensor` | `temperature`, `humidity`, `ble_online` | — *(sensor telemetry only)* |
| `YoloUNO_Hub` | `online`, `away_mode`, `fw_version`, `wifi_channel`, `rssi`, `ip` | `setAwayMode` (`{"away_mode": true/false}`) |
| `Edge_AI_Cam` | `ai_event`, `ai_confidence`, `fps`, `gpu_util` | `ackAlert` (`{"clear": true}`) |

---

### 3. Remote Dashboard (T11) & RuleChain / Alert (T12, T13)

* **Public Dashboard (T11):** Available at the link in [coreiot_configs/README.md](coreiot_configs/README.md) (or import `smarthome_dashboard.json` into CoreIOT). Supports historical temperature/humidity/light charts, per-node online status, remote light & `Away Mode` toggles, and AI alert acknowledgment.
* **RuleChain Flows in `root_rule_chain.json` (T12, T13):**
  1. `Route Devices` branches incoming telemetry by `metadata.deviceName`:
     * **`BLE_Env_Sensor`:** `Check Temp Over 40` (`temperature > 40 °C`) → creates a `High Temperature` (`CRITICAL`) Alarm and sends an alert email; when `temperature <= 40 °C` (`Check Temp Normal`) → clears the alarm (`Clear High Temp Alarm`).
     * **`Bedroom_Node`:** `Check Dark & Light Off` (`light < 200 && sw1_bed_light == false`) → sends RPC `setSwitch` to turn on the bedroom light (`Auto Turn On Light`).
     * **`Edge_AI_Cam`:** `Route Edge AI Event` handles `fire` → `Fire Alarm` (`CRITICAL`) and `intrusion` → `Intrusion Alarm` (`CRITICAL`) with email notifications; `none` / `clear` clears `Clear Fire Alarm` & `Clear Intrusion Alarm`.

---

### 4. Standalone Layer 3 Testing (`test_coreiot_mock.py`)

To verify CoreIOT Dashboard widgets, RuleChain alarms, RPCs, or OTA updates without running hardware or the full Gateway:

```powershell
cd coreiot_configs
python .\test_coreiot_mock.py
```

*(Ensure `GATEWAY_TOKEN` in `test_coreiot_mock.py` and the recipient email address in `root_rule_chain.json` match your CoreIOT account before importing or running.)*
