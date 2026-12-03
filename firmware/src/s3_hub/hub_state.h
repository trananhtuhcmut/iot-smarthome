#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "espnow_protocol.h"

// ==================== HARDWARE & NETWORK CONFIGURATION ====================
#define NEO_PIN          45    // Built-in NeoPixel RGB LED on YoloUNO (ESP32-S3)
#define LED_COUNT        1
#define NEO_BRIGHTNESS   60    // Brightness 0-255
#define PIN_BOOT_BTN     0     // Built-in BOOT button (hold 5s to reset NVS)

#define FALLBACK_CHANNEL  1
#define FALLBACK_AP_SSID  "YoloUNO_Offline"
#define FALLBACK_AP_PASS  "12345678"
#define DEFAULT_MQTT_PORT 1883

#define ESPNOW_TIMEOUT_MS       10000 // >10s without packet from WROOM -> Offline
#define HISTORY_MAX_POINTS      30    // Keep last 30 samples for offline chart
#define HISTORY_MIN_INTERVAL_MS 2000

#define FW_NAME    "YoloUNO_Hub_FW"
#define FW_VERSION "1.4.1-ota-demo"

// ==================== 5 LOCAL MQTT TOPICS (CONTRACT 2) ====================
extern const char* TOPIC_TELEMETRY;
extern const char* TOPIC_HUB_STATUS;
extern const char* TOPIC_CMD_SWITCH;
extern const char* TOPIC_CMD_MODE;
extern const char* TOPIC_AI_ALERT;
extern const char* TOPIC_CMD_OTA;
extern const char* TOPIC_OTA_STATUS;

// ==================== SHARED ENUMS & STRUCTS ====================
enum NetState : uint8_t {
  NET_INIT             = 0, // Red: Initializing / connecting to Wi-Fi
  NET_ONLINE           = 1, // Green: Wi-Fi OK + MQTT OK
  NET_MQTT_OFFLINE_LAN = 2, // Purple: Wi-Fi LAN OK, MQTT offline/error
  NET_WIFI_OFFLINE_AP  = 3  // Blue: Wi-Fi lost / Unconfigured -> AP channel 1
};

enum EspNowTxAction : uint8_t {
  TX_CMD_WROOM  = 1,
  TX_SYNC_LVGL  = 2,
  TX_ALERT_LVGL = 3
};

enum WifiProvState : uint8_t {
  PROV_IDLE       = 0,
  PROV_PENDING    = 1, // Wait 500ms for browser to finish loading saved.html
  PROV_CONNECTING = 2, // Connecting to router (keep SoftAP alive in parallel)
  PROV_SUCCESS    = 3, // Got IP -> keep AP for 5s so user can see assigned IP
  PROV_FAILED     = 4  // Wrong password -> report error for 8s then return to normal FSM
};

struct AppConfig {
  char     wifi_ssid[33];
  char     wifi_pass[65];
  char     mqtt_host[65];
  uint16_t mqtt_port;
  char     mqtt_user[33];
  char     mqtt_pass[65];
};

struct EspNowRxItem {
  uint8_t mac[6];
  EspNowPacket pkt;
};

struct SystemState {
  float    temperature   = 0.0f;
  float    humidity      = 0.0f;
  uint16_t light_lux     = 0;
  uint8_t  switch_mask   = 0;
  bool     away_mode     = false;
  bool     espnow_online = false;
  bool     ble_online    = false;
  uint8_t  alert_code    = ALERT_NONE;
  char     alert_msg[32] = "OK";
  uint16_t last_rx_seq   = 0;
  uint32_t last_rx_ms    = 0;
};

struct HistoryPoint {
  float temp;
  float hum;
};

// ==================== SHARED VARIABLES ACROSS MODULES ====================
extern SemaphoreHandle_t xStateMutex;
extern SemaphoreHandle_t xConfigMutex;
extern SemaphoreHandle_t xMqttPubTelemetrySem;
extern SemaphoreHandle_t xWsBroadcastSem;
extern QueueHandle_t     xEspNowRxQueue;
extern QueueHandle_t     xEspNowTxQueue;

extern volatile NetState currentNetState;
extern SystemState       sysState;
extern HistoryPoint      envHistory[HISTORY_MAX_POINTS];
extern uint8_t           historyHead;
extern uint8_t           historyCount;

extern volatile bool          mqttConfigDirty;
extern volatile bool          pendingReboot;
extern uint32_t               pendingRebootAtMs;
extern volatile WifiProvState wifiProvState;
extern volatile bool          provIpDelivered;
extern volatile uint32_t      apShutdownAtMs;
extern uint32_t               provStartAtMs;
extern char                   provAssignedIp[20];


extern SemaphoreHandle_t xOtaStatusSem;
extern volatile bool     otaInProgress;
extern char              otaStatusState[16];
extern char              otaStatusError[64];

// ==================== UTILITIES & NVS MANAGEMENT ====================
void        initHubIpc();
const char* netStateToStr(NetState st);
void        setNetState(NetState nextState);
void        notifyWebClients();
void        queueEspNowAction(EspNowTxAction action);
void        printMac(const uint8_t* mac);

// Call only while HOLDING xStateMutex
void        pushEnvHistoryLocked(float temp, float hum);
SystemState getStateSnapshot();

AppConfig   getConfigSnapshot();
void        loadConfigFromNvs();
void        saveConfigToNvs(const AppConfig& cfg);
void        clearConfigNvs();

bool        applyToggleFromUi();
bool        applyAwayFromUi();