#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <Update.h>
#include "config.h"

enum class OtaStatus : uint8_t { Idle, InProgress, Success, Failed };

class OtaManager {
 public:
  void begin();
  void handleUpload(WebServer& server);
  void handleInfo(WebServer& server);
  OtaStatus status() const { return _status; }
  const char* errorMessage() const { return _error; }
  uint8_t progress() const { return _progress; }
  const char* runningVersion() const { return AppConfig::FW_VERSION; }

  void setEventCallback(void (*cb)(const char*, const char*)) { _eventCb = cb; }

 private:
  OtaStatus _status = OtaStatus::Idle;
  char _error[96] = {0};
  uint8_t _progress = 0;
  bool _busy = false;
  void (*_eventCb)(const char*, const char*) = nullptr;
};
