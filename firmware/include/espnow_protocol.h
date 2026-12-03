#pragma once
#include <stdint.h>

// Node identifiers in the ESP-NOW network
enum NodeId : uint8_t {
  NODE_S3_HUB     = 1, // ESP32-S3 (YoloUNO) coordinating Layer 1
  NODE_WROOM_ROOM = 2, // ESP32-WROOM light sensor, 1 light relay, 1 button & BLE reader
  NODE_LVGL_PANEL = 3  // ESP32 + 2.8" touchscreen display (N03)
};

// Packet types
enum MsgType : uint8_t {
  MSG_TELEMETRY  = 1, // WROOM -> S3: sensor data, BLE status & light state
  MSG_COMMAND    = 2, // LVGL/Gateway -> S3 -> WROOM: toggle light or Away Mode command
  MSG_STATE_SYNC = 3, // S3 -> LVGL: sync overall state from WROOM / LAN UI / CoreIOT
  MSG_ALERT      = 4  // S3 -> LVGL: emergency alert from Edge AI / RuleChain
};

// Alert codes displayed as pop-ups on LVGL and Local Web T07
enum AlertCode : uint8_t {
  ALERT_NONE            = 0,
  ALERT_INTRUSION       = 1, // AI detected an intruder while Away Mode is active
  ALERT_FIRE            = 2, // AI detected fire/smoke
  ALERT_TEMP_HIGH       = 3, // Temperature exceeded threshold
  ALERT_GATEWAY_OFFLINE = 4  // Lost connection to Local Gateway
};

// Switch bitmask (only 1 bedroom light relay, kept as bitmask for easy expansion)
#define SW_BED_LIGHT_BIT  (1 << 0) // sw1_bed_light (Bedroom light relay)

typedef struct __attribute__((packed)) {
  uint8_t   node_id;        // Sender ID (enum NodeId) - 1 byte
  uint8_t   msg_type;       // Packet type (enum MsgType) - 1 byte
  uint16_t  seq;            // Packet sequence number (for packet loss tracking) - 2 bytes

  // Environmental data
  float     temperature;    // °C (read via BLE from ESP32-C3 Mini) - 4 bytes
  float     humidity;       // %RH (read via BLE from ESP32-C3 Mini) - 4 bytes
  uint16_t  light_lux;      // Scaled brightness 0 - 1000 from MH-Sensor - 2 bytes

  // Control state
  uint8_t   switch_mask;    // Switch bitmask (uses SW_BED_LIGHT_BIT) - 1 byte
  uint8_t   away_mode;      // 0 = Home, 1 = Away - 1 byte

  // Alert from Gateway / Edge AI forwarded back to Layer 1
  uint8_t   alert_code;     // enum AlertCode - 1 byte
  char      alert_msg[32];  // Short ASCII string displayed on LVGL - 32 bytes

  // 2-tier Layer 1 wireless connection status
  uint8_t   espnow_online;  // 1 = WROOM online, 0 = S3 reports WROOM offline (>10s) - 1 byte
  uint8_t   ble_online;     // 1 = C3 node online, 0 = BLE disconnected - 1 byte
} EspNowPacket;             // Total actual size: 51 bytes