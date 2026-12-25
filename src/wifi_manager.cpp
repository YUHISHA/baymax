#include "wifi_manager.h"

static const char* WIFI_NS = "beymax_wifi";
static const byte DNS_PORT = 53;

void WifiManager::begin(const DeviceSettings& settings) {
  _deviceName = settings.deviceName;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(_deviceName.c_str());
  WiFi.setAutoReconnect(true);
  loadCredentials();

  if (hasCredentials()) {
    Serial.printf("[WIFI] Found saved SSID '%s', connecting...\n", _ssid.c_str());
    connectSta();
  } else {
    Serial.println("[WIFI] No credentials, starting AP config portal");
    startAp();
  }
}

void WifiManager::loadCredentials() {
  _prefs.begin(WIFI_NS, true);
  _ssid = _prefs.getString("ssid", "");
  _pass = _prefs.getString("pass", "");
  _prefs.end();
}

void WifiManager::saveCredentials() {
  _prefs.begin(WIFI_NS, false);
  _prefs.putString("ssid", _ssid);
  _prefs.putString("pass", _pass);
  _prefs.end();
}

void WifiManager::setCredentials(const String& ssid, const String& pass) {
  _ssid = ssid;
  _pass = pass;
  saveCredentials();
  Serial.printf("[WIFI] Credentials saved for '%s'\n", _ssid.c_str());
  _failCount = 0;
  connectSta();
}

void WifiManager::clearCredentials() {
  _prefs.begin(WIFI_NS, false);
  _prefs.clear();
  _prefs.end();
  _ssid = "";
  _pass = "";
}

void WifiManager::connectSta() {
  if (_ssid.isEmpty()) { startAp(); return; }
  if (_apStarted) {
    _dns.stop();
    WiFi.softAPdisconnect(true);
    _apStarted = false;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(_deviceName.c_str());
  WiFi.begin(_ssid.c_str(), _pass.c_str());
  _state = WifiState::Connecting;
  _lastAttemptMs = millis();
  Serial.printf("[WIFI] Connecting to %s...\n", _ssid.c_str());
}

void WifiManager::startAp() {
  WiFi.mode(WIFI_AP);
  String apName = String("Beymax-Setup");
  WiFi.softAP(apName.c_str());
  IPAddress apIP = WiFi.softAPIP();
  _dns.start(DNS_PORT, "*", apIP);
  _apStarted = true;
  _state = WifiState::APMode;
  Serial.printf("[WIFI] AP mode '%s' IP=%s\n", apName.c_str(), apIP.toString().c_str());
}

void WifiManager::loop(uint32_t nowMs) {
  if (_state == WifiState::APMode) {
    _dns.processNextRequest();
    return;
  }

  if (_state == WifiState::Connecting) {
    if (WiFi.status() == WL_CONNECTED) {
      _state = WifiState::Connected;
      _failCount = 0;
      Serial.printf("[WIFI] Connected. IP=%s RSSI=%d\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
      return;
    }
    if (nowMs - _lastAttemptMs > 15000) {
      _failCount++;
      Serial.printf("[WIFI] Connect timeout (fail %u)\n", _failCount);
      if (_failCount >= 3) {
        Serial.println("[WIFI] Too many failures, starting AP portal");
        startAp();
      } else {
        // retry
        WiFi.disconnect();
        WiFi.begin(_ssid.c_str(), _pass.c_str());
        _lastAttemptMs = nowMs;
      }
    }
    return;
  }

  if (_state == WifiState::Connected) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[WIFI] Lost connection, reconnecting...");
      _state = WifiState::Connecting;
      _lastAttemptMs = nowMs;
      WiFi.disconnect();
      WiFi.begin(_ssid.c_str(), _pass.c_str());
    }
    return;
  }

  if (_state == WifiState::Idle || _state == WifiState::Failed) {
    if (hasCredentials() && (nowMs - _lastAttemptMs > _retryIntervalMs)) {
      connectSta();
    }
  }
}

bool WifiManager::ensureConnected(uint32_t /*nowMs*/) {
  return WiFi.status() == WL_CONNECTED;
}

String WifiManager::ipString() const {
  if (_state == WifiState::APMode) return WiFi.softAPIP().toString();
  if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
  return String("0.0.0.0");
}

String WifiManager::ssid() const {
  if (_state == WifiState::APMode) return String("Beymax-Setup (AP)");
  return WiFi.SSID();
}

int WifiManager::rssi() const {
  if (WiFi.status() == WL_CONNECTED) return WiFi.RSSI();
  return 0;
}
