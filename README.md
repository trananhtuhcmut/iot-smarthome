<div align="center">

# 🏠 Autonomous Local-First Smart Home & Cloud Sync IoT System

**A 3-Tier Edge-to-Cloud Smart Home & Security Platform built on ESP32 / ESP32-S3, Local GPU Edge AI, and CoreIOT Cloud**

[![PlatformIO](https://img.shields.io/badge/Firmware-PlatformIO%20%7C%20Arduino--ESP32-orange?logo=platformio)](firmware/)
[![LVGL](https://img.shields.io/badge/HMI-LVGL%208.4%20(2.8%22%20CYD)-blue)](firmware/src/lvgl_panel/)
[![Python](https://img.shields.io/badge/Gateway-Python%203.10--3.12%20%7C%20FastAPI-3776AB?logo=python&logoColor=white)](gateway/)
[![YOLO11](https://img.shields.io/badge/Edge%20AI-Ultralytics%20YOLO11n%20%7C%20CUDA%20FP16-76B900?logo=nvidia&logoColor=white)](gateway/edge_ai/)
[![SQLite](https://img.shields.io/badge/Offline%20Queue-SQLite%20WAL-003B57?logo=sqlite&logoColor=white)](gateway/core/offline_db.py)
[![CoreIOT](https://img.shields.io/badge/Cloud-CoreIOT%20Gateway%20API-00897B)](coreiot_configs/)

*Group **AntiIoT** - Class CC02 - Course: IoT Development - Semester 261 - Ho Chi Minh City University of Technology (HCMUT)*

</div>

---

## 📖 Overview

Most low-cost smart home systems fail when Internet connectivity drops, lose sensor readings during network outages, and compromise household privacy by streaming raw indoor video to cloud servers.

This project implements a **Local-First, Three-Tier IoT Architecture** that keeps environmental sensing, room switching, wall-panel HMI controls, LAN dashboards, and GPU-accelerated hazard detection **100% operational offline**, while automatically buffering telemetry in SQLite and synchronizing two-way with **CoreIOT Cloud** whenever WAN access is available.

### System Architecture

```mermaid
flowchart LR
    subgraph L1["Layer 1: Embedded Nodes & HMI (ESP32)"]
        BLE["BLE_Env_Sensor<br/>(ESP32 + DHT11)"] -->|"BLE GATT (T03)"| WROOM["Bedroom_Node<br/>(ESP32-WROOM + LDR + Relay)"]
        WROOM <-->|"ESP-NOW (T06)"| HUB["YoloUNO_Hub<br/>(ESP32-S3 + Web UI T07)"]
        LVGL["2.8-inch LVGL Panel<br/>(CYD HMI - N03)"] <-->|"ESP-NOW (T06)"| HUB
    end

    subgraph L2["Layer 2: Local IoT Gateway (PC + RTX 4050)"]
        HUB <-->|"Local MQTT :1883"| BROKER["Eclipse Mosquitto"]
        BROKER <--> CORE["Gateway Core (T08, T15)<br/>SQLite WAL + OTA Proxy :8088"]
        BROKER <--> LANUI["FastAPI LAN Web UI (T10)<br/>Zero-CDN :8000"]
        CAM["USB Webcam"] --> AI["Edge AI Worker (T09, N04)<br/>YOLO11n CUDA + MJPEG :8001"]
        AI <--> BROKER
    end

    subgraph L3["Layer 3: CoreIOT Cloud"]
        CORE <-->|"MQTT Gateway API<br/>v1/gateway/*"| CLOUD["CoreIOT Platform<br/>Dashboard (T11) · RuleChain (T12)<br/>Alerts (T13) · OTA Server (T14)"]
    end
```

---

## ✨ Key Capabilities & Measured Performance

| Feature | Implementation Highlights | Verified Results |
| :--- | :--- | :--- |
| **Multi-Protocol Layer-1 Mesh** (`T03`, `T06`) | `BLE_Env_Sensor` (`0x181A`) $\rightarrow$ `Bedroom_Node` $\rightarrow$ `YoloUNO_Hub` & `LVGL Panel` over packed 51-byte `EspNowPacket` with 1–13 auto-channel scanning. | **75.2 ms** avg 1-way control latency; **0.00%** packet loss at 2–8 m. |
| **4-State Network FSM & Local UI** (`T07`, `N03`) | Embedded HTTP (`:80`) + WebSocket (`:81`) UI (`http://yolouno.local/`), `YoloUNO_Offline` SoftAP rescue, and 2.8" LVGL touch panel with 5 NVS themes. | Uninterrupted local control & overheat alerts (`>= 40.0 °C`) during router/WAN loss. |
| **Zero-Loss Offline Gateway** (`T08`, `T10`, `T15`) | Eclipse Mosquitto (`:1883`), zero-CDN FastAPI LAN Dashboard (`:8000`), and SQLite WAL FIFO store-and-forward queue with multi-hop stale-link filtering. | **100%** backfill integrity (**28/28** queued packets synced in **3.52 s**). |
| **Dual-Model GPU Edge AI** (`T09`, `N04`) | Concurrent `yolo11n.pt` (COCO person) + custom `fire_best.pt` (fire/smoke) on RTX 4050 CUDA FP16 with 6-frame streak filter & live MJPEG (`:8001`). | **93.2%** target mAP@50; **48.9 FPS** (**3.93x** faster than CPU); **119.7 ms** alert dispatch. |
| **Cloud Sync & Verified OTA** (`T11`–`T14`) | 4 logical CoreIOT devices, RuleChain automation (`> 40 °C`, `< 200 lx`, AI alarms), SMTP emails, and Gateway-proxied SHA-256 OTA (`:8088`). | **27.75 s** avg end-to-end OTA flash & reboot with NVS credentials preserved. |

---

## 🔌 Layer 1: Embedded Hardware, Wireless Mesh & Touch Panel (`firmware/`)

### 1. Hardware & Pinout Summary

| Node / Env | Board | Peripherals & GPIO Mapping | Role |
| :--- | :--- | :--- | :--- |
| `ble_env_node` | ESP32 DevKit V1 | **DHT11** (`GPIO 4`), Status LED (`GPIO 2`) | Samples temp/humidity every `3s` and broadcasts BLE GATT notifications (`SmartHome_BLE_Env`). |
| `wroom_room` | ESP32-WROOM | **LDR Light Sensor** (`GPIO 34`, ADC1), **Relay** (`GPIO 26`), **Button** (`GPIO 27`) | Aggregates BLE + light (`0–1000`), drives bedroom light, syncs via ESP-NOW, auto-cancels Away Mode on manual press. |
| `yolouno_s3` | YoloUNO (ESP32-S3) | **NeoPixel RGB** (`GPIO 45`), **BOOT Reset** (`GPIO 0`, hold `>= 5s`) | Central ESP-NOW $\leftrightarrow$ MQTT hub, hosts Local Web/WS Server (`T07`), SoftAP rescue, and OTA client (`T14`). |
| `lvgl_panel` | ESP32-2432S028 (CYD) | 2.8" SPI TFT LCD + XPT2046 Touch (`320x240`) | Wall-mounted LVGL 8.4 HMI (`N03`) for room telemetry, switches, 5 themes, and security pop-ups. |

> [!TIP]
> **YoloUNO_Hub NeoPixel State Codes:**
> 🔴 **Red** (`NET_INIT`) · 🟢 **Green** (`NET_ONLINE`: Wi-Fi + MQTT) · 🟣 **Purple** (`NET_MQTT_OFFLINE_LAN`) · 🔵 **Blue** (`NET_WIFI_OFFLINE_AP`: SoftAP `YoloUNO_Offline`) · 🟡 **Blinking Amber** (`OTA_UPDATING`)

### 2. Directory Structure (`firmware/`)

<details>
<summary>Click to expand <code>firmware/</code> tree</summary>

```text
firmware/
├── platformio.ini              # Build/upload config for 4 targets (yolouno_s3, wroom_room, ble_env_node, lvgl_panel)
├── include/
│   ├── ble_protocol.h          # BLE GATT device name & UUIDs (Service 0x181A, Char beb5483e-...)
│   └── espnow_protocol.h       # Shared packed 51-byte EspNowPacket binary contract
├── data/                       # LittleFS Web UI assets (T07) flashed to YoloUNO S3
│   ├── index.html              # Real-time dashboard, WebSocket client (:81) & 30-pt sensor chart
│   ├── config.html             # Captive-portal 2.4 GHz Wi-Fi & MQTT Broker configuration page
│   └── saved.html              # Configuration confirmation & assigned LAN IP feedback page
└── src/
    ├── ble_env_node/main.cpp   # Node 1: DHT11 acquisition + BLE GATT Server (FreeRTOS)
    ├── wroom_room/main.cpp     # Node 2: BLE Client + LDR + Relay + Push Button + ESP-NOW
    ├── s3_hub/                 # Node 3: YoloUNO ESP32-S3 Hub (FSM, HTTP/WS, MQTT, NeoPixel, OTA)
    └── lvgl_panel/             # Node 4: 2.8" CYD Touch Panel (LVGL 8.4 + NVS Themes + Alerts)
```

</details>

### 3. Build & Flash Firmware (PlatformIO)

Open a terminal inside `firmware/` (or use **PlatformIO Project Tasks** in VS Code):

```powershell
# 1. Upload LittleFS HTML assets to YoloUNO S3 (required once for T07 Web UI)
pio run -e yolouno_s3 -t uploadfs

# 2. Build & flash firmware for all four boards
pio run -e yolouno_s3 -t upload
pio run -e wroom_room -t upload
pio run -e ble_env_node -t upload
pio run -e lvgl_panel -t upload
```

> [!IMPORTANT]
> Flash `yolouno_s3` first, read its printed Wi-Fi STA MAC address from the Serial Monitor (`115200` baud), and update `S3_HUB_MAC` in both [`wroom_room/main.cpp`](firmware/src/wroom_room/main.cpp) and [`lvgl_panel/main.cpp`](firmware/src/lvgl_panel/main.cpp) before flashing the child nodes.

---

## 🖥️ Layer 2: Local IoT Gateway, LAN Web UI & Edge AI (`gateway/`)

### 1. Directory Structure (`gateway/`)

<details>
<summary>Click to expand <code>gateway/</code> tree</summary>

```text
gateway/
├── mosquitto/
│   └── mosquitto.conf          # Eclipse Mosquitto LAN broker config (0.0.0.0:1883)
├── core/
│   ├── offline_db.py           # SQLite WAL offline FIFO buffer & event audit log
│   └── gateway_core.py         # Local MQTT <-> CoreIOT sync (T08, T15) & LAN OTA HTTP server (:8088)
├── web_ui/
│   ├── server.py               # FastAPI + WebSocket + REST API backend (port 8000, T10)
│   └── static/index.html       # Zero-CDN offline-capable dark-mode LAN dashboard
├── edge_ai/
│   ├── ai_worker.py            # Dual-model YOLO11n GPU worker + MJPEG server (:8001, T09, N04)
│   ├── train_fire.py           # YOLO11n transfer-learning script for fire/smoke detection
│   ├── benchmark_ai.py         # CPU FP32 vs. CUDA FP16 inference benchmark
│   └── weights/fire_best.pt    # Trained fire/smoke detection weights
├── mock_tools/
│   └── mock_s3_hub.py          # ESP32-S3 simulator for hardware-free testing
├── run_all.py                  # Unified single-terminal Python launcher (--no-ai, --with-mock)
├── start_gateway.ps1           # Multi-window PowerShell launcher
├── .env.example                # Environment variable template
├── requirements.txt            # Core Gateway & FastAPI dependencies
└── requirements-ai.txt         # Edge AI dependencies (Ultralytics, OpenCV, NVML)
```

</details>

### 2. Prerequisites & Installation

* **OS & Runtime:** Windows 10/11 (64-bit), Python `3.10`–`3.12`, [Eclipse Mosquitto](https://mosquitto.org/download/) (`C:\Program Files\mosquitto\mosquitto.exe`).
* **GPU (recommended for `N04`):** NVIDIA CUDA-capable GPU (tested on **RTX 4050 Laptop GPU 6GB VRAM** with PyTorch `cu124`). Set `AI_DEVICE=cpu` to run without a GPU.

#### Step 1 - Install Python Dependencies
```powershell
cd gateway

# 1. Core Gateway & LAN Web UI
pip install -r requirements.txt

# 2. Edge AI (GPU machines)
pip install torch torchvision --index-url [https://download.pytorch.org/whl/cu124](https://download.pytorch.org/whl/cu124)
pip install -r requirements-ai.txt

# Verify CUDA detection
python -c "import torch; print('CUDA:', torch.cuda.is_available(), '| GPU:', torch.cuda.get_device_name(0) if torch.cuda.is_available() else 'CPU')"
```

#### Step 2 - Stop Default Windows Mosquitto Service & Open Firewall Ports
1. Open `services.msc` (`Win + R`), stop **Mosquitto Broker**, and set Startup type to **Manual** (avoids port `1883` binding conflicts).
2. Run PowerShell as **Administrator** to allow inbound LAN connections for MQTT, Web UI, MJPEG Video, and Proxied OTA:

```powershell
New-NetFirewallRule -DisplayName "SmartHome MQTT 1883"   -Direction Inbound -Protocol TCP -LocalPort 1883 -Action Allow
New-NetFirewallRule -DisplayName "SmartHome WebUI 8000"  -Direction Inbound -Protocol TCP -LocalPort 8000 -Action Allow
New-NetFirewallRule -DisplayName "SmartHome EdgeAI 8001" -Direction Inbound -Protocol TCP -LocalPort 8001 -Action Allow
New-NetFirewallRule -DisplayName "SmartHome OTA 8088"    -Direction Inbound -Protocol TCP -LocalPort 8088 -Action Allow
```

#### Step 3 - Configure `gateway/.env`
```powershell
copy .env.example .env
```

```env
COREIOT_HOST=app.coreiot.io
COREIOT_PORT=1883
COREIOT_TOKEN=<YOUR_COREIOT_GATEWAY_ACCESS_TOKEN>
YOLOUNO_DEVICE_TOKEN=<YOUR_YOLOUNO_HUB_ACCESS_TOKEN>
GATEWAY_LAN_IP=
CAMERA_SOURCE=0
AI_DEVICE=cuda
FIRE_MODEL_PATH=weights/fire_best.pt
```

### 3. Running Layer 2

```powershell
# Option A: Unified single-terminal launcher (recommended)
python run_all.py

# Lightweight mode (no AI) or hardware-free simulation
python run_all.py --no-ai --with-mock

# Option B: Multi-window PowerShell launcher
.\start_gateway.ps1
```

<details>
<summary>Option C: Launch the 4 Gateway services manually in separate terminals</summary>

```powershell
# 1. Mosquitto MQTT Broker
& "C:\Program Files\mosquitto\mosquitto.exe" -c .\mosquitto\mosquitto.conf -v

# 2. Local IoT Gateway Core (T08 + T15 + T14 OTA Proxy)
python .\core\gateway_core.py

# 3. Local LAN Web UI (T10)
python .\web_ui\server.py

# 4. Edge AI GPU Worker (T09 + N04)
python .\edge_ai\ai_worker.py
```

</details>

* **Local Access:** Open [http://127.0.0.1:8000](http://127.0.0.1:8000) on the Gateway PC, or `http://<PC_LAN_IP>:8000` from any phone/laptop on the same Wi-Fi LAN.
* **First-Time Hub Provisioning:** Connect to Wi-Fi **`YoloUNO_Offline`** (password `12345678`), open `http://192.168.4.1/config`, and enter your 2.4 GHz Wi-Fi credentials plus `<PC_LAN_IP>` (`1883`).

---

## ☁️ Layer 3: CoreIOT Cloud Dashboard, RuleChain, Alerts & OTA (`coreiot_configs/`)

### 1. Directory Structure (`coreiot_configs/`)

```text
coreiot_configs/
├── smarthome_dashboard.json    # Exported CoreIOT SmartHome remote Dashboard (T11)
├── root_rule_chain.json        # Root RuleChain: routing, alarms, RPCs & emails (T12, T13)
├── test_coreiot_mock.py        # Standalone Python Gateway mock tester for Layer 3
├── yolouno_v1.4.0.bin          # Sample compiled binary for CoreIOT OTA testing (T14)
└── README.md                   # Public Dashboard URL & configuration notes
```

### 2. CoreIOT Gateway API Device Mapping (`T15`)

`gateway_core.py` authenticates with `app.coreiot.io:1883` using `COREIOT_TOKEN`, registers four logical devices on `v1/gateway/connect`, and publishes 13-digit millisecond-timestamped telemetry batches to `v1/gateway/telemetry`:

| CoreIOT Sub-Device | Telemetry Keys | Inbound RPC (`v1/gateway/rpc`) |
| :--- | :--- | :--- |
| **`Bedroom_Node`** | `espnow_online`, `light`, `sw1_bed_light` | `setSwitch` (`{"switch": "sw1_bed_light", "state": true/false}`) |
| **`BLE_Env_Sensor`** | `temperature`, `humidity`, `ble_online` | - *(sensor telemetry only)* |
| **`YoloUNO_Hub`** | `online`, `away_mode`, `fw_version`, `wifi_channel`, `rssi`, `ip` | `setAwayMode` (`{"away_mode": true/false}`) |
| **`Edge_AI_Cam`** | `ai_event`, `ai_confidence`, `fps`, `gpu_util` | `ackAlert` (`{"clear": true}`) |

### 3. RuleChain Automation & Alerting (`T12`, `T13`)

Imported via [`root_rule_chain.json`](coreiot_configs/root_rule_chain.json), incoming telemetry is branched by `Route Devices` (`metadata.deviceName`):

1. **`BLE_Env_Sensor` (Thermal Guard):** `temperature > 40 °C` triggers a `CRITICAL` **High Temperature** alarm and dispatches an SMTP email notification; `temperature <= 40 °C` clears the alarm automatically.
2. **`Bedroom_Node` (Ambient Light Automation):** `light < 200 && sw1_bed_light == false` sends an RPC `setSwitch` command (`Auto Turn On Light`) down through the Gateway to turn on the bedroom light.
3. **`Edge_AI_Cam` (24/7 Hazard & Intrusion Alerts):** `ai_event == "fire"` or `"intrusion"` creates a `CRITICAL` alarm and sends an email alert; `"none"` / `"clear"` clears active security alarms.

---

## 🧪 Testing & Benchmarking

```powershell
# 1. CPU FP32 vs. CUDA FP16 dual-model AI benchmark (inside gateway/)
python .\edge_ai\benchmark_ai.py

# 2. Retrain custom fire/smoke detector (inside gateway/)
python .\edge_ai\train_fire.py

# 3. Standalone CoreIOT Cloud mock test (inside coreiot_configs/)
python .\test_coreiot_mock.py
```

* **Offline SQLite Backfill (`T08` + `T15`):** Unplug the router's WAN cable while keeping local Wi-Fi active. Room controls and AI alerts continue working while `SQLite Queue` increments on the LAN Dashboard; restoring WAN automatically flushes all buffered packets in FIFO order to CoreIOT.
* **Proxied Verified OTA (`T14`):** Upload a new `.bin` to CoreIOT OTA Updates and assign it to `YoloUNO_Hub`. `gateway_core.py` downloads it via HTTPS, verifies byte size and `SHA-256`, hosts it on `http://<PC_LAN_IP>:8088/firmware.bin`, and triggers `TaskOtaWorker` on the ESP32-S3.
