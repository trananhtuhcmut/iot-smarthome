#pragma once

// BLE advertised device name (used for filtering on WROOM and nRF Connect app)
#define BLE_DEVICE_NAME   "SmartHome_BLE_Env"

// Standard Bluetooth SIG Service UUID for Environmental Sensing (0x181A)
#define BLE_SERVICE_UUID  "181A"

// Characteristic UUID sending "temp,hum" string (e.g., "28.5,65.2")
// ASCII format lets nRF Connect app read values directly for T03 evidence screenshots
#define BLE_CHAR_ENV_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"