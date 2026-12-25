#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "types.h"
#include "config.h"
#include "settings_manager.h"
#include "wifi_manager.h"
#include "reaction_engine.h"
#include "sensor_manager.h"
#include "time_manager.h"
#include "ota_manager.h"

class WebServerManager {
 public:
  void begin(SettingsManager& settingsMgr, DeviceSettings& settings, WifiManager& wifi,
             ReactionEngine& reaction, SensorManager& sensors, TimeManager& timeMgr,
             OtaManager& ota);
  void loop();

  void setTimeSyncCallback(void (*cb)()) { _timeSyncCb = cb; }
  void setRestartCallback(void (*cb)()) { _restartCb = cb; }

 private:
  void registerRoutes();
  void handleRoot();
  void handleStatus();
  void handleGetSettings();
  void handlePostSettings();
  void handlePostReaction();
  void handleTimeSync();
  void handleGetReactions();
  void handlePostReactions();
  void handleRestart();
  void handleWifiConfig();
  void handleWifiConfigPost();
  void handleOtaInfo();
  void handleOtaUpload();
  void handleNotFound();
  void sendCors();
  void sendJson(int code, const JsonDocument& doc);

  WebServer _server{80};

  SettingsManager* _settingsMgr = nullptr;
  DeviceSettings* _settings = nullptr;
  WifiManager* _wifi = nullptr;
  ReactionEngine* _reaction = nullptr;
  SensorManager* _sensors = nullptr;
  TimeManager* _time = nullptr;
  OtaManager* _ota = nullptr;

  void (*_timeSyncCb)() = nullptr;
  void (*_restartCb)() = nullptr;
};
