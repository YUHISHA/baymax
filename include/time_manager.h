#pragma once

#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "types.h"

class TimeManager {
 public:
  void begin(const DeviceSettings& settings);
  void applySettings(const DeviceSettings& settings);
  bool syncNtp(uint32_t timeoutMs = 8000);
  void update(uint32_t nowMs);

  String timeString() const;
  String dateString() const;
  bool isSynced() const { return _synced; }
  time_t now() const { return ::time(nullptr); }

 private:
  bool _synced = false;
  bool _use24 = true;
  char _tzPosix[48] = {0};
};
