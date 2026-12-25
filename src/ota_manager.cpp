#include "ota_manager.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

void OtaManager::begin() {
  // On successful boot, mark the running OTA partition valid so rollback does not trigger.
  const esp_partition_t* running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  if (running && esp_ota_get_state_partition(running, &state) == ESP_OK) {
    if (state == ESP_OTA_IMG_PENDING_VERIFY) {
      esp_ota_mark_app_valid_cancel_rollback();
      Serial.println("[OTA] Marked current app valid (rollback cancelled)");
    }
  }
  if (running) {
    Serial.printf("[OTA] Running partition: %s (size %lu)\n", running->label, (unsigned long)running->size);
  }
}

void OtaManager::handleInfo(WebServer& server) {
  JsonDocument doc;
  doc["version"] = AppConfig::FW_VERSION;
  doc["status"] = (_status == OtaStatus::InProgress) ? "in_progress" :
                  (_status == OtaStatus::Success ? "success" :
                   (_status == OtaStatus::Failed ? "failed" : "idle"));
  doc["progress"] = _progress;
  doc["error"] = _error;
  const esp_partition_t* running = esp_ota_get_running_partition();
  doc["partition"] = running ? running->label : "unknown";
  String out;
  serializeJson(doc, out);
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", out);
}

void OtaManager::handleUpload(WebServer& server) {
  if (_busy) {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(409, "application/json", "{\"ok\":false,\"error\":\"OTA already in progress\"}");
    return;
  }

  size_t contentLength = (size_t)server.clientContentLength();
  if (contentLength < 1024 || contentLength > 1700000) {
    _status = OtaStatus::Failed;
    strlcpy(_error, "Invalid firmware size", sizeof(_error));
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid firmware size\"}");
    return;
  }

  const esp_partition_t* updatePartition = esp_ota_get_next_update_partition(nullptr);
  if (!updatePartition) {
    _status = OtaStatus::Failed;
    strlcpy(_error, "No OTA partition available", sizeof(_error));
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(500, "application/json", "{\"ok\":false,\"error\":\"No OTA partition\"}");
    return;
  }
  if (contentLength > updatePartition->size) {
    _status = OtaStatus::Failed;
    strlcpy(_error, "Firmware larger than OTA partition", sizeof(_error));
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(413, "application/json", "{\"ok\":false,\"error\":\"Firmware too large\"}");
    return;
  }

  _busy = true;
  _status = OtaStatus::InProgress;
  _progress = 0;
  _error[0] = 0;
  Serial.printf("[OTA] Update start: %u bytes -> %s\n", (unsigned int)contentLength, updatePartition->label);
  if (_eventCb) _eventCb("ota_start", "Update started");

  if (!Update.begin(contentLength, U_FLASH)) {
    strlcpy(_error, Update.errorString(), sizeof(_error));
    Serial.printf("[OTA] Update.begin failed: %s\n", _error);
    _busy = false;
    _status = OtaStatus::Failed;
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(500, "application/json", "{\"ok\":false,\"error\":\"Update begin failed\"}");
    if (_eventCb) _eventCb("ota_error", _error);
    return;
  }

  WiFiClient client = server.client();
  client.setTimeout(15000);
  uint8_t buffer[1024];
  size_t remaining = contentLength;
  size_t written = 0;
  uint8_t lastReported = 0;

  while (remaining > 0) {
    if (!client.connected()) break;
    size_t want = min(sizeof(buffer), remaining);
    int got = client.read(buffer, want);
    if (got < 0) break;
    if (got == 0) {
      delay(1);
      continue;
    }
    size_t w = Update.write(buffer, got);
    if (w != (size_t)got) {
      strlcpy(_error, Update.errorString(), sizeof(_error));
      break;
    }
    written += w;
    remaining -= w;
    _progress = (uint8_t)((written * 100) / contentLength);
    if (_progress >= lastReported + 5 || remaining == 0) {
      lastReported = _progress;
      if (_eventCb) {
        char pbuf[8];
        snprintf(pbuf, sizeof(pbuf), "%u", (unsigned)_progress);
        _eventCb("ota_progress", pbuf);
      }
    }
  }

  if (written != contentLength) {
    Update.abort();
    if (!_error[0]) strlcpy(_error, "Interrupted upload", sizeof(_error));
    _status = OtaStatus::Failed;
    _busy = false;
    Serial.printf("[OTA] Failed: %s (%u/%u)\n", _error, (unsigned)written, (unsigned)contentLength);
    if (_eventCb) _eventCb("ota_error", _error);
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Interrupted upload\"}");
    return;
  }

  if (!Update.end(true)) {
    strlcpy(_error, Update.errorString(), sizeof(_error));
    _status = OtaStatus::Failed;
    _busy = false;
    Serial.printf("[OTA] Update.end failed: %s\n", _error);
    if (_eventCb) _eventCb("ota_error", _error);
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(500, "application/json", "{\"ok\":false,\"error\":\"Update verification failed\"}");
    return;
  }

  _status = OtaStatus::Success;
  _progress = 100;
  _busy = false;
  Serial.println("[OTA] Update complete. Rebooting...");
  if (_eventCb) _eventCb("ota_success", "Rebooting");

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", "{\"ok\":true,\"message\":\"Update complete, rebooting\"}");
  delay(250);
  ESP.restart();
}
