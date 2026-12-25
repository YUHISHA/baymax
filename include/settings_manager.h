#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "types.h"
#include "config.h"

class SettingsManager {
 public:
  bool begin();
  void load(DeviceSettings& settings);
  void save(const DeviceSettings& settings);
  void reset(DeviceSettings& settings);

 private:
  Preferences _prefs;
  bool _ready = false;
};
