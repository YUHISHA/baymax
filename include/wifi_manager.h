#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <Preferences.h>
#include "config.h"
#include "types.h"

enum class WifiState : uint8_t { Idle, Connecting, Connected, APMode, Failed };

class WifiManager {
 public:
  void begin(const DeviceSettings& settings);
  void loop(uint32_t nowMs);
  bool ensureConnected(uint32_t nowMs);

  bool isConnected() const { return WiFi.status() == WL_CONNECTED; }
  bool isApMode() const { return _state == WifiState::APMode; }
  WifiState state() const { return _state; }
  String ipString() const;
  String ssid() const;
  int rssi() const;

  bool hasCredentials() const { return _ssid.length() > 0; }
  void setCredentials(const String& ssid, const String& pass);
  void clearCredentials();
  void startAp();

  // called by web server to know if we should serve portal
  bool portalActive() const { return _state == WifiState::APMode; }

 private:
  void connectSta();
  void loadCredentials();
  void saveCredentials();
  void setupAp();

  WifiState _state = WifiState::Idle;
  String _ssid;
  String _pass;
  String _deviceName;
  uint32_t _lastAttemptMs = 0;
  uint32_t _retryIntervalMs = 15000;
  uint8_t _failCount = 0;
  DNSServer _dns;
  bool _apStarted = false;
  Preferences _prefs;
};
