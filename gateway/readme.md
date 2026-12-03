# Local IoT Gateway (Layer 2) — Quick Start Guide

## 1. First-Time Installation

Run the following commands in PowerShell inside the `gateway/` directory:

```powershell
# Required for Gateway Core, LAN Web UI, and Local MQTT Broker
pip install -r requirements.txt
winget install -e --id EclipseFoundation.Mosquitto

# Optional: Edge AI with NVIDIA GPU (CUDA)
pip install torch torchvision --index-url https://download.pytorch.org/whl/cu124
pip install -r requirements-ai.txt
```  

Verify CUDA GPU detection (optional):
```powershell
python -c "import torch; print('CUDA:', torch.cuda.is_available(), '| GPU:', torch.cuda.get_device_name(0) if torch.cuda.is_available() else 'CPU')"
```

---

## 2. One-Time Windows Setup (Broker & Firewall)

Open PowerShell as **Administrator** and run these commands so ESP32 devices on your LAN can reach the broker and OTA server without getting blocked (`rc=-2`):

```powershell
# 1. Disable default Mosquitto service (it locks port 1883 to 127.0.0.1 only)
Stop-Service mosquitto -Force -ErrorAction SilentlyContinue
Set-Service mosquitto -StartupType Manual -ErrorAction SilentlyContinue

# 2. Allow inbound LAN traffic for MQTT (1883), Web UI (8000), Edge AI (8001), and OTA (8088)
New-NetFirewallRule -DisplayName "SmartHome MQTT 1883 Any"   -Direction Inbound -Protocol TCP -LocalPort 1883 -Profile Any -Action Allow
New-NetFirewallRule -DisplayName "SmartHome WebUI 8000 Any"  -Direction Inbound -Protocol TCP -LocalPort 8000 -Profile Any -Action Allow
New-NetFirewallRule -DisplayName "SmartHome EdgeAI 8001 Any" -Direction Inbound -Protocol TCP -LocalPort 8001 -Profile Any -Action Allow
New-NetFirewallRule -DisplayName "SmartHome OTA 8088 Any"    -Direction Inbound -Protocol TCP -LocalPort 8088 -Profile Any -Action Allow
```

---

## 3. Configure `.env`

Copy the template and fill in your CoreIOT tokens:

```powershell
copy .env.example .env
```

Edit `gateway/.env`:
- `COREIOT_TOKEN`: Access Token of your **Gateway** device on CoreIOT.
- `YOLOUNO_DEVICE_TOKEN`: Access Token of the **`YoloUNO_Hub`** child device on CoreIOT (required for OTA).
- `GATEWAY_LAN_IP`: Leave blank for auto-detection, or set your PC's Wi-Fi IPv4 manually if you have virtual adapters (WSL/VMware/Tailscale).

---

## 4. Run the Gateway

Inside `gateway/`, start all services in a single terminal (press `Ctrl + C` to stop everything cleanly):

```powershell
# Full stack (Mosquitto + Gateway Core + LAN Web UI + Edge AI)
python run_all.py

# Lightweight mode: test YoloUNO S3 + CoreIOT + OTA (no webcam/AI)
python run_all.py --no-ai

# Mock mode: test without physical ESP32 hardware
python run_all.py --no-ai --with-mock
```

---

## 5. Connect YoloUNO S3 & Quick Verification

1. **Find your PC's LAN IPv4 address** (to enter as Broker IP on `http://yolouno.local/config`, port `1883`):
   ```powershell
   Get-NetIPAddress -AddressFamily IPv4 | Where-Object {$_.InterfaceAlias -match "Wi-Fi|Ethernet"} | Select-Object InterfaceAlias, IPAddress
   ```
2. **Verify Mosquitto is listening on LAN** (must show `0.0.0.0:1883`, not `127.0.0.1:1883`):
   ```powershell
   netstat -ano | findstr :1883
   ```
3. **Open Local LAN Web UI:** `http://127.0.0.1:8000` (or `http://<PC_LAN_IP>:8000` from your phone).