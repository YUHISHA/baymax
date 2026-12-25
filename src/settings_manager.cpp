#include "settings_manager.h"

static const char* NS = "beymax";

bool SettingsManager::begin() {
  _ready = _prefs.begin(NS, false);
  if (!_ready) {
    Serial.println("[SETTINGS] Preferences begin failed");
  }
  return _ready;
}

void SettingsManager::load(DeviceSettings& s) {
  if (!_ready) return;
  String dev = _prefs.getString("devName", s.deviceName);
  String tzp = _prefs.getString("tzPosix", s.timezonePosix);
  String tzn = _prefs.getString("tzName", s.timezoneName);
  strlcpy(s.deviceName, dev.c_str(), sizeof(s.deviceName));
  strlcpy(s.timezonePosix, tzp.c_str(), sizeof(s.timezonePosix));
  strlcpy(s.timezoneName, tzn.c_str(), sizeof(s.timezoneName));

  s.use24Hour = _prefs.getBool("use24h", s.use24Hour);
  s.showClock = _prefs.getBool("showClock", s.showClock);
  s.brightness = (uint8_t)_prefs.getUChar("bright", s.brightness);
  s.animSpeed = (uint8_t)_prefs.getUChar("animSpd", s.animSpeed);
  s.sensorSensitivity = (uint8_t)_prefs.getUChar("sens", s.sensorSensitivity);
  s.idleSleepyMs = (uint32_t)_prefs.getULong("idleSleepy", s.idleSleepyMs);
  s.idleSleepMs = (uint32_t)_prefs.getULong("idleSleep", s.idleSleepMs);
  s.enableTouch = _prefs.getBool("enTouch", s.enableTouch);
  s.enableShake = _prefs.getBool("enShake", s.enableShake);
  s.enableTilt = _prefs.getBool("enTilt", s.enableTilt);
  s.enableIdle = _prefs.getBool("enIdle", s.enableIdle);

  Serial.printf("[SETTINGS] Loaded (device=%s tz=%s)\n", s.deviceName, s.timezoneName);
}

void SettingsManager::save(const DeviceSettings& s) {
  if (!_ready) return;
  _prefs.putString("devName", s.deviceName);
  _prefs.putString("tzPosix", s.timezonePosix);
  _prefs.putString("tzName", s.timezoneName);
  _prefs.putBool("use24h", s.use24Hour);
  _prefs.putBool("showClock", s.showClock);
  _prefs.putUChar("bright", s.brightness);
  _prefs.putUChar("animSpd", s.animSpeed);
  _prefs.putUChar("sens", s.sensorSensitivity);
  _prefs.putULong("idleSleepy", s.idleSleepyMs);
  _prefs.putULong("idleSleep", s.idleSleepMs);
  _prefs.putBool("enTouch", s.enableTouch);
  _prefs.putBool("enShake", s.enableShake);
  _prefs.putBool("enTilt", s.enableTilt);
  _prefs.putBool("enIdle", s.enableIdle);
  Serial.println("[SETTINGS] Saved");
}

void SettingsManager::reset(DeviceSettings& s) {
  if (_ready) _prefs.clear();
  DeviceSettings d;
  s = d;
  save(s);
  Serial.println("[SETTINGS] Reset to defaults");
}
