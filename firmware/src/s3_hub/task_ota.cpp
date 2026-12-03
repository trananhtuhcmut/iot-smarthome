#include "task_ota.h"
#include "hub_state.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>

struct OtaJob {
  char     url[192];
  char     version[32];
  char     title[48];
  uint32_t expectedSize;
};

static OtaJob pendingOtaJob = {"", "", "", 0};

static void reportOtaStatus(const char* state, const char* errMsg = "") {
  if (xSemaphoreTake(xStateMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    strncpy(otaStatusState, state, sizeof(otaStatusState) - 1);
    otaStatusState[sizeof(otaStatusState) - 1] = '\0';
    strncpy(otaStatusError, errMsg, sizeof(otaStatusError) - 1);
    otaStatusError[sizeof(otaStatusError) - 1] = '\0';
    xSemaphoreGive(xStateMutex);
  }
  if (xOtaStatusSem != nullptr) {
    xSemaphoreGive(xOtaStatusSem);
  }
}

static void TaskOtaWorker(void* pvParameters) {
  OtaJob job = pendingOtaJob;
  Serial.printf("\n[OTA] >>> Bat dau tai firmware %s (%s) tu: %s\n",
                job.version, job.title, job.url);

  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(15000);

  if (!http.begin(job.url)) {
    Serial.println("[OTA] Loi khoi tao HTTPClient!");
    reportOtaStatus("FAILED", "http_begin_failed");
    otaInProgress = false;
    vTaskDelete(NULL);
    return;
  }

  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[OTA] Tai file that bai, HTTP code=%d\n", httpCode);
    char errBuf[32];
    snprintf(errBuf, sizeof(errBuf), "http_%d", httpCode);
    reportOtaStatus("FAILED", errBuf);
    http.end();
    otaInProgress = false;
    vTaskDelete(NULL);
    return;
  }

  int contentLen = http.getSize();
  if (contentLen <= 0 && job.expectedSize > 0) {
    contentLen = (int)job.expectedSize;
  }

  if (contentLen <= 0) {
    Serial.println("[OTA] Khong xac dinh duoc kich thuoc file .bin!");
    reportOtaStatus("FAILED", "invalid_size");
    http.end();
    otaInProgress = false;
    vTaskDelete(NULL);
    return;
  }

  if (!Update.begin((size_t)contentLen, U_FLASH)) {
    Serial.printf("[OTA] Khong du bo nho flash OTA (can %d bytes)\n", contentLen);
    Update.printError(Serial);
    reportOtaStatus("FAILED", "not_enough_space");
    http.end();
    otaInProgress = false;
    vTaskDelete(NULL);
    return;
  }

  WiFiClient* stream = http.getStreamPtr();
  uint8_t  buff[1024];
  size_t   written    = 0;
  int      lastPct    = -1;
  uint32_t lastDataMs = millis();

  while (http.connected() && written < (size_t)contentLen) {
    size_t avail = stream->available();
    if (avail > 0) {
      size_t toRead = (avail > sizeof(buff)) ? sizeof(buff) : avail;
      int len = stream->readBytes(buff, toRead);
      if (len > 0) {
        if (Update.write(buff, (size_t)len) != (size_t)len) {
          Update.printError(Serial);
          break;
        }
        written   += (size_t)len;
        lastDataMs = millis();

        int pct = (int)((written * 100ULL) / (size_t)contentLen);
        if (pct / 10 != lastPct / 10) {
          lastPct = pct;
          Serial.printf("[OTA] Dang nap flash: %d%% (%u/%d bytes)\n",
                        pct, (unsigned)written, contentLen);
        }
      }
    } else {
      if (millis() - lastDataMs > 10000) {
        Serial.println("[OTA] Timeout cho du lieu HTTP!");
        break;
      }
      vTaskDelay(pdMS_TO_TICKS(5));
    }
    vTaskDelay(pdMS_TO_TICKS(1)); // Yield CPU to prevent Watchdog trigger
  }

  http.end();

  if (written == (size_t)contentLen && Update.end(true)) {
    Serial.printf("[OTA] >>> NAP THANH CONG %u bytes! Khoi dong lai sang ban %s...\n",
                  (unsigned)written, job.version);
    vTaskDelay(pdMS_TO_TICKS(500));
    ESP.restart();
  } else {
    Serial.printf("[OTA] NAP THAT BAI (%u/%d bytes)!\n", (unsigned)written, contentLen);
    Update.abort();
    reportOtaStatus("FAILED", "flash_write_failed");
    otaInProgress = false;
  }

  vTaskDelete(NULL);
}

bool requestOtaUpdate(const char* url, const char* version, const char* title, uint32_t expectedSize) {
  if (otaInProgress) {
    Serial.println("[OTA] Dang co tien trinh OTA chay -> Bo qua.");
    return false;
  }
  if (url == nullptr || strlen(url) == 0) {
    return false;
  }
  if (version != nullptr && strcmp(version, FW_VERSION) == 0) {
    Serial.printf("[OTA] Mach dang o san phien ban %s -> Bo qua.\n", FW_VERSION);
    return false;
  }

  strncpy(pendingOtaJob.url, url, sizeof(pendingOtaJob.url) - 1);
  pendingOtaJob.url[sizeof(pendingOtaJob.url) - 1] = '\0';
  strncpy(pendingOtaJob.version, version ? version : "", sizeof(pendingOtaJob.version) - 1);
  pendingOtaJob.version[sizeof(pendingOtaJob.version) - 1] = '\0';
  strncpy(pendingOtaJob.title, title ? title : "", sizeof(pendingOtaJob.title) - 1);
  pendingOtaJob.title[sizeof(pendingOtaJob.title) - 1] = '\0';
  pendingOtaJob.expectedSize = expectedSize;

  otaInProgress = true;
  BaseType_t ok = xTaskCreatePinnedToCore(TaskOtaWorker, "OtaWorker", 8192, nullptr, 1, nullptr, 0);
  if (ok != pdPASS) {
    otaInProgress = false;
    reportOtaStatus("FAILED", "task_create_failed");
    return false;
  }
  return true;
}