#include <Arduino.h>
#include <esp_random.h>
#include <NimBLEDevice.h>
#include <DHT.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "ble_protocol.h"

// ==================== HARDWARE CONFIGURATION (ESP32-S3 N16R8) ====================
// 1 = Generate random mock data (no sensor attached)
// 0 = Read from real DHT11 sensor on GPIO 4
#define USE_MOCK_SENSOR  0

#define PIN_DHT          4      // DHT11 DATA pin connected to GPIO 4
#define DHT_TYPE         DHT11
#define PIN_STATUS_LED   2      // Built-in blue LED on ESP32 DevKit V1
#define PIN_OUT_LOW      18     // Moved from GPIO 5 to GPIO 18 to avoid strapping pin

const uint32_t UPDATE_INTERVAL_MS = 3000;

// ==================== DATA STRUCTURES & FREERTOS IPC ====================
struct EnvReading {
  float temp;
  float hum;
};

QueueHandle_t     xSensorQueue = nullptr;
SemaphoreHandle_t xLedPulseSem = nullptr;

// ==================== GLOBAL OBJECTS ====================
DHT dht(PIN_DHT, DHT_TYPE);
NimBLEServer* pServer = nullptr;
NimBLECharacteristic* pEnvChar = nullptr;

volatile bool deviceConnected = false;

float simTemp = 28.5f;
float simHum  = 65.0f;

void setStatusLed(uint8_t r, uint8_t g, uint8_t b) {
  digitalWrite(PIN_STATUS_LED, (r > 0 || g > 0 || b > 0) ? HIGH : LOW);
}

// ==================== BLE CONNECTION CALLBACKS (NimBLE 2.x) ====================
class EnvServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* server, NimBLEConnInfo& connInfo) override {
    deviceConnected = true;
    Serial.printf("[BLE] Client %s connected!\n", connInfo.getAddress().toString().c_str());
  }

  void onDisconnect(NimBLEServer* server, NimBLEConnInfo& connInfo, int reason) override {
    deviceConnected = false;
    Serial.printf("[BLE] Client disconnected (reason=%d) -> Restarting Advertising...\n", reason);
    NimBLEDevice::startAdvertising();
  }
};

static EnvServerCallbacks serverCallbacks;

// ==================== INITIALIZE BLE SERVER ====================
void initBleServer() {
  NimBLEDevice::init(BLE_DEVICE_NAME);

  pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(&serverCallbacks);

  NimBLEService* pService = pServer->createService(BLE_SERVICE_UUID);
  pEnvChar = pService->createCharacteristic(
    BLE_CHAR_ENV_UUID,
    NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY
  );

  pEnvChar->setValue("28.5,65.0");
  pService->start();

  NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();
  pAdvertising->setName(BLE_DEVICE_NAME);
  pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
  pAdvertising->enableScanResponse(true);
  pAdvertising->start();

  Serial.printf("[BLE] Advertising '%s' (MAC: %s)\n",
                BLE_DEVICE_NAME,
                NimBLEDevice::getAddress().toString().c_str());
}

// ==================== READ / GENERATE SENSOR DATA ====================
bool readEnvData(EnvReading& out) {
#if USE_MOCK_SENSOR
  float deltaTemp = random(-6, 7) / 10.0f;
  float deltaHum  = random(-15, 16) / 10.0f;

  simTemp = constrain(simTemp + deltaTemp, 25.0f, 36.0f);
  simHum  = constrain(simHum + deltaHum, 50.0f, 85.0f);

  out.temp = simTemp;
  out.hum  = simHum;
  return true;
#else
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    Serial.println("[DHT11] Sensor read failed! Check DATA wire (GPIO 4) and 3.3V power.");
    return false;
  }
  out.temp = t;
  out.hum  = h;
  return true;
#endif
}

// ==================== TASK 1: PERIODIC SENSOR READ (PRIORITY 2) ====================
void TaskSensor(void* pvParameters) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  EnvReading reading;

  for (;;) {
    if (readEnvData(reading)) {
      xQueueOverwrite(xSensorQueue, &reading);
    }
    vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(UPDATE_INTERVAL_MS));
  }
}

// ==================== TASK 2: UPDATE & NOTIFY BLE (PRIORITY 3) ====================
void TaskBleNotify(void* pvParameters) {
  EnvReading reading;

  for (;;) {
    if (xQueueReceive(xSensorQueue, &reading, portMAX_DELAY) == pdTRUE) {
      char payload[24];
      snprintf(payload, sizeof(payload), "%.1f,%.1f", reading.temp, reading.hum);

      pEnvChar->setValue((const uint8_t*)payload, strlen(payload));

      bool connected = deviceConnected;
      if (connected) {
        pEnvChar->notify();
        xSemaphoreGive(xLedPulseSem);
      }

      Serial.printf("[BLE %s] Temp: %.1f C | Hum: %.1f %% | Payload: '%s' (%s)\n",
                    USE_MOCK_SENSOR ? "MOCK" : "DHT11",
                    reading.temp, reading.hum, payload,
                    connected ? "Notified" : "Waiting for connection");
    }
  }
}

// ==================== TASK 3: NON-BLOCKING STATUS LED (PRIORITY 1) ====================
void TaskStatusLed(void* pvParameters) {
  for (;;) {
    if (deviceConnected) {
      if (xSemaphoreTake(xLedPulseSem, pdMS_TO_TICKS(200)) == pdTRUE) {
        setStatusLed(0, 25, 0);
        vTaskDelay(pdMS_TO_TICKS(40));
        setStatusLed(0, 0, 0);
      }
    } else {
      setStatusLed(0, 0, 25);
      vTaskDelay(pdMS_TO_TICKS(80));
      setStatusLed(0, 0, 0);

      for (int i = 0; i < 14 && !deviceConnected; i++) {
        vTaskDelay(pdMS_TO_TICKS(100));
      }
      xSemaphoreTake(xLedPulseSem, 0);
    }
  }
}

// ==================== SETUP & LOOP ====================
void setup() {
  Serial.begin(115200);
  delay(1500);

  randomSeed(esp_random());
  pinMode(PIN_STATUS_LED, OUTPUT);
  setStatusLed(0, 0, 0);

  pinMode(PIN_OUT_LOW, OUTPUT);
  digitalWrite(PIN_OUT_LOW, LOW);

#if !USE_MOCK_SENSOR
  dht.begin();
#endif

  xSensorQueue = xQueueCreate(1, sizeof(EnvReading));
  xLedPulseSem = xSemaphoreCreateBinary();

  initBleServer();

  xTaskCreate(TaskBleNotify, "BleNotify", 4096, nullptr, 3, nullptr);
  xTaskCreate(TaskSensor,    "Sensor",    3072, nullptr, 2, nullptr);
  xTaskCreate(TaskStatusLed, "StatusLed", 2048, nullptr, 1, nullptr);

  Serial.printf("[SYSTEM] ESP32-S3 FreeRTOS BLE Server ready! (Mode: %s)\n",
                USE_MOCK_SENSOR ? "MOCK RANDOM" : "REAL DHT11");
}

void loop() {
  vTaskDelete(NULL);
}