# Layer 2: Local IoT Gateway, LAN Web UI & Edge AI (`gateway/`)

Local-first PC gateway layer connecting Layer 1 (**YoloUNO S3 Hub** over Mosquitto MQTT) with Layer 3 (**CoreIOT Cloud** over MQTT Gateway API), while providing an offline SQLite buffer, a real-time FastAPI LAN Web UI, and GPU-accelerated YOLOv11 Edge AI surveillance.

---

## 1. Directory Structure

```text
gateway/
├── mosquitto/
│   └── mosquitto.conf          # LAN Mosquitto broker config (listener 1883 0.0.0.0, allow_anonymous true)
├── core/
│   ├── offline_db.py           # Thread-safe SQLite WAL queue (telemetry_queue + event_logs)
│   └── gateway_core.py         # Active Gateway Core: Local MQTT <-> SQLite <-> CoreIOT Cloud
├── web_ui/
│   ├── server.py               # FastAPI + WebSocket + REST backend (port 8000)
│   └── static/index.html       # Zero-CDN offline LAN dashboard with 4 themes & live charts
├── edge_ai/
│   ├── ai_worker.py            # YOLOv11n Person + Fire/Smoke detector + MJPEG stream (port 8001)
│   ├── train_fire.py           # Transfer learning script for custom fire/smoke weights
│   ├── benchmark_ai.py         # CPU vs GPU inference FPS & latency benchmark
│   └── weights/fire_best.pt    # Trained fire/smoke detection weights
├── mock_tools/
│   └── mock_s3_hub.py          # Mock ESP32-S3 Hub publishing telemetry & handling commands
├── start_gateway.ps1           # Launches Mosquitto, Gateway Core, Web UI, and Edge AI
├── .env.example                # Environment template (copy to .env)
├── requirements.txt            # Core Python packages (paho-mqtt, fastapi, uvicorn, dotenv)
└── requirements-ai.txt         # Edge AI packages (ultralytics, opencv-python, pynvml, ...)
```

---

## 2. Services & Responsibilities

### A. Mosquitto Broker (`mosquitto/mosquitto.conf`)
* Listens on `0.0.0.0:1883` with anonymous LAN connections enabled so YoloUNO S3 and local Python workers can connect immediately.

### B. Gateway Core & Offline Buffer (`core/gateway_core.py`, `core/offline_db.py`)
* **Local MQTT Topics (`LOCAL_MQTT_HOST:1883`):**
  * Subscribes: `smarthome/bedroom/telemetry`, `smarthome/hub/status`, `smarthome/ai/alert`, `smarthome/ai/telemetry`.
  * Publishes: `smarthome/cmd/switch`, `smarthome/cmd/mode`, `smarthome/ai/alert`, `smarthome/gateway/status` (retained `cloud_online` & `queue_size`).
* **CoreIOT Gateway API (`COREIOT_HOST:1883`, authenticated via `COREIOT_TOKEN`):**
  * Registers 4 sub-devices on `v1/gateway/connect`: `Bedroom_Node`, `BLE_Env_Sensor`, `YoloUNO_Hub`, `Edge_AI_Cam`.
  * Enqueues millisecond-timestamped telemetry payloads into SQLite (`gateway_buffer.db`, WAL mode) and flushes FIFO batches to `v1/gateway/telemetry` whenever CoreIOT is online.
  * Translates inbound CoreIOT RPCs on `v1/gateway/rpc` (`setSwitch`, `setAwayMode`, `ackAlert`) to Local MQTT and acknowledges `{"success": true/false}` back to CoreIOT.

### C. Local LAN Web UI (`web_ui/server.py`)
* Serves `web_ui/static/index.html` on `http://0.0.0.0:8000`.
* **HTTP & WebSocket Endpoints:**
  * `GET /`: Offline LAN dashboard UI.
  * `GET /api/state`: Full state snapshot (hub, gateway queue, bedroom sensors, AI status, active alert, 30-point history, 25 event logs).
  * `POST /api/cmd/switch`: Toggle `sw1_bed_light` (`{"switch": "sw1_bed_light", "state": true/false}`).
  * `POST /api/cmd/mode`: Toggle Away Mode (`{"away_mode": true/false}`).
  * `POST /api/cmd/clear_alert`: Publish clear alert (`alert_code: 0`, `event: "clear"`).
  * `POST /api/test/alert`: Inject simulated AI alert for end-to-end testing.
  * `WS /ws`: Real-time state broadcast to all connected browsers.

### D. Edge AI Worker (`edge_ai/ai_worker.py`)
* Runs YOLOv11 person detection (`PERSON_MODEL_PATH=yolo11n.pt`) and optional fire/smoke detection (`FIRE_MODEL_PATH=weights/fire_best.pt`) on `AI_DEVICE=cuda` or `cpu`.
* Anti-false-positive filtering: requires `STREAK_REQUIRED = 6` consecutive frames (`CONF_PERSON = 0.60`, `CONF_FIRE = 0.45`) and enforces `ALERT_COOLDOWN = 10.0s` before publishing to `smarthome/ai/alert`. Intrusion alerts only trigger while `away_mode` is enabled.
* Publishes live FPS, GPU utilization (via `pynvml`), and event telemetry to `smarthome/ai/telemetry` every `2s`.
* Serves live annotated MJPEG video at `http://0.0.0.0:8001/video_feed`.

---

## 3. Setup & Usage

1. **Install dependencies** (from `gateway/`):
   ```powershell
   pip install -r requirements.txt

   # For Edge AI (NVIDIA CUDA GPU)
   pip install torch torchvision --index-url https://download.pytorch.org/whl/cu124
   pip install -r requirements-ai.txt
   ```
2. **Stop default Windows Mosquitto service & open firewall ports (`1883`, `8000`, `8001`)** (Administrator PowerShell):
   ```powershell
   New-NetFirewallRule -DisplayName "Mosquitto MQTT Broker 1883" -Direction Inbound -Protocol TCP -LocalPort 1883 -Action Allow
   New-NetFirewallRule -DisplayName "SmartHome LAN Web UI 8000" -Direction Inbound -Protocol TCP -LocalPort 8000 -Action Allow
   New-NetFirewallRule -DisplayName "SmartHome Edge AI MJPEG 8001" -Direction Inbound -Protocol TCP -LocalPort 8001 -Action Allow
   ```
3. **Configure environment:**
   ```powershell
   copy .env.example .env
   ```
   Fill `COREIOT_TOKEN`, `CAMERA_SOURCE`, `AI_DEVICE`, and `FIRE_MODEL_PATH` (e.g. `weights/fire_best.pt`) in `.env`.

4. **Start all services:**
   ```powershell
   # With real ESP32-S3 Hub
   .\start_gateway.ps1

   # With simulated ESP32-S3 Hub (no hardware required)
   .\start_gateway.ps1 -WithMock
   ```
   Then open `http://127.0.0.1:8000` (or `http://<PC-IPv4>:8000` from another LAN device).

5. **Benchmarking & Training:**
   ```powershell
   python .\edge_ai\benchmark_ai.py
   python .\edge_ai\train_fire.py
   ```
