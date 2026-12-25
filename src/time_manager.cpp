#include "time_manager.h"

void TimeManager::begin(const DeviceSettings& settings) {
  applySettings(settings);
}

void TimeManager::applySettings(const DeviceSettings& settings) {
  _use24 = settings.use24Hour;
  strncpy(_tzPosix, settings.timezonePosix, sizeof(_tzPosix) - 1);
  _tzPosix[sizeof(_tzPosix) - 1] = 0;
  // POSIX TZ: "NPT-5:45" means UTC+5:45 (sign inverted in POSIX)
  setenv("TZ", _tzPosix, 1);
  tzset();
}

bool TimeManager::syncNtp(uint32_t timeoutMs) {
  // Configure NTP (uses TZ env). Nepal has no DST.
  configTzTime(_tzPosix, "pool.ntp.org", "time.nist.gov", "time.google.com");
  Serial.printf("[TIME] NTP sync started (TZ=%s)\n", _tzPosix);
  uint32_t start = millis();
  struct tm timeinfo;
  while ((millis() - start) < timeoutMs) {
    if (getLocalTime(&timeinfo, 250)) {
      _synced = (timeinfo.tm_year + 1900) >= 2024;
      if (_synced) {
        Serial.printf("[TIME] Synced: %04d-%02d-%02d %02d:%02d:%02d\n",
                      timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                      timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
        return true;
      }
    }
    delay(100);
  }
  Serial.println("[TIME] NTP sync timeout (will keep running; clock may be unsynced)");
  return false;
}

void TimeManager::update(uint32_t /*nowMs*/) {
  // nothing periodic for now; time is read from system clock
}

String TimeManager::timeString() const {
  struct tm t;
  if (!getLocalTime(&t, 5)) {
    return _use24 ? "--:--" : "--:-- --";
  }
  char buf[16];
  if (_use24) {
    strftime(buf, sizeof(buf), "%H:%M", &t);
  } else {
    strftime(buf, sizeof(buf), "%I:%M %p", &t);
  }
  return String(buf);
}

String TimeManager::dateString() const {
  struct tm t;
  if (!getLocalTime(&t, 5)) {
    return "Date not set";
  }
  char buf[24];
  strftime(buf, sizeof(buf), "%a %Y-%m-%d", &t);
  return String(buf);
}
