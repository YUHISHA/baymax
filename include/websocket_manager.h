#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebSocketsServer.h>
#include "types.h"
#include "config.h"
#include "settings_manager.h"
#include "reaction_engine.h"
#include "sensor_manager.h"
#include "time_manager.h"
#include "wifi_manager.h"

class WebSocketManager {
 public:
  WebSocketManager() : _ws(81) {}

  void begin(uint16_t port, SettingsManager& settingsMgr, DeviceSettings& settings,
             ReactionEngine& reaction, SensorManager& sensors, TimeManager& timeMgr,
             WifiManager& wifi);
  void loop(uint32_t nowMs);
  void broadcastEvent(const char* kind, const char* payload = nullptr);
  int clientCount();

  void setGestureCallback(void (*cb)(GestureEvent)) { _gestureCb = cb; }
  void setRestartCallback(void (*cb)()) { _restartCb = cb; }

 private:
  static void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
  void handleText(uint8_t num, const uint8_t* payload, size_t length);
  void broadcastStatus();

  WebSocketsServer _ws;
  SettingsManager* _settingsMgr = nullptr;
  DeviceSettings* _settings = nullptr;
  ReactionEngine* _reaction = nullptr;
  SensorManager* _sensors = nullptr;
  TimeManager* _time = nullptr;
  WifiManager* _wifi = nullptr;
  uint32_t _lastBroadcastMs = 0;
  uint8_t _lastMood = 255;

  void (*_gestureCb)(GestureEvent) = nullptr;
  void (*_restartCb)() = nullptr;

  static WebSocketManager* _instance;
};
