#include "web_server.h"
#include <WiFi.h>
#include <LittleFS.h>

static const char* PORTAL_HTML = R"HTML(<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>
<title>Beymax Setup</title>
<style>body{font-family:system-ui,Arial;margin:24px;background:#111;color:#eee} .card{max-width:420px;margin:auto;background:#1c1c1c;padding:20px;border-radius:12px}
label{display:block;margin-top:12px} input{width:100%;padding:10px;margin-top:6px;border-radius:8px;border:1px solid #333;background:#0f0f0f;color:#fff;box-sizing:border-box}
button{margin-top:16px;width:100%;padding:12px;border:0;border-radius:8px;background:#4f8cff;color:#fff;font-size:16px}
small{color:#aaa}</style></head><body><div class='card'>
<h2>Beymax Wi-Fi Setup</h2><p><small>Connect your desk companion to Wi-Fi.</small></p>
<form method='POST' action='/wifi'>
<label>Wi-Fi SSID<input name='ssid' required maxlength='32'></label>
<label>Password<input name='pass' type='password' maxlength='64'></label>
<button type='submit'>Save & Connect</button>
</form></div></body></html>)HTML";

static const char* PORTAL_OK_HTML = R"HTML(<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>
<title>Beymax Setup</title><style>body{font-family:system-ui;background:#111;color:#eee;margin:40px;text-align:center}</style></head>
<body><h2>Saved!</h2><p>Beymax is connecting to Wi-Fi. This access point will close shortly.</p>
<p>If it fails, reconnect to <b>Beymax-Setup</b> and try again.</p></body></html>)HTML";

void WebServerManager::begin(SettingsManager& settingsMgr, DeviceSettings& settings, WifiManager& wifi,
                             ReactionEngine& reaction, SensorManager& sensors, TimeManager& timeMgr,
                             OtaManager& ota) {
  _settingsMgr = &settingsMgr;
  _settings = &settings;
  _wifi = &wifi;
  _reaction = &reaction;
  _sensors = &sensors;
  _time = &timeMgr;
  _ota = &ota;
  registerRoutes();
  _server.begin();
  Serial.println("[WEB] HTTP server started on port 80");
}

void WebServerManager::loop() {
  _server.handleClient();
}

void WebServerManager::sendCors() {
  _server.sendHeader("Access-Control-Allow-Origin", "*");
  _server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  _server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void WebServerManager::sendJson(int code, const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  sendCors();
  _server.send(code, "application/json", out);
}

void WebServerManager::registerRoutes() {
  _server.on("/", HTTP_GET, [this]() { handleRoot(); });
  _server.on("/wifi", HTTP_GET, [this]() { handleWifiConfig(); });
  _server.on("/wifi", HTTP_POST, [this]() { handleWifiConfigPost(); });

  _server.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  _server.on("/api/settings", HTTP_GET, [this]() { handleGetSettings(); });
  _server.on("/api/settings", HTTP_POST, [this]() { handlePostSettings(); });
  _server.on("/api/reaction", HTTP_POST, [this]() { handlePostReaction(); });
  _server.on("/api/time/sync", HTTP_POST, [this]() { handleTimeSync(); });
  _server.on("/api/reactions", HTTP_GET, [this]() { handleGetReactions(); });
  _server.on("/api/reactions", HTTP_POST, [this]() { handlePostReactions(); });
  _server.on("/api/device/restart", HTTP_POST, [this]() { handleRestart(); });
  _server.on("/api/ota", HTTP_GET, [this]() { handleOtaInfo(); });
  _server.on("/api/ota", HTTP_POST, [this]() { handleOtaUpload(); });

  // CORS preflight
  _server.on("/api/status", HTTP_OPTIONS, [this]() { sendCors(); _server.send(204); });
  _server.on("/api/settings", HTTP_OPTIONS, [this]() { sendCors(); _server.send(204); });
  _server.on("/api/reaction", HTTP_OPTIONS, [this]() { sendCors(); _server.send(204); });
  _server.on("/api/time/sync", HTTP_OPTIONS, [this]() { sendCors(); _server.send(204); });
  _server.on("/api/reactions", HTTP_OPTIONS, [this]() { sendCors(); _server.send(204); });
  _server.on("/api/device/restart", HTTP_OPTIONS, [this]() { sendCors(); _server.send(204); });
  _server.on("/api/ota", HTTP_OPTIONS, [this]() { sendCors(); _server.send(204); });

  _server.onNotFound([this]() { handleNotFound(); });
}

void WebServerManager::handleRoot() {
  if (_wifi && _wifi->portalActive()) {
    handleWifiConfig();
    return;
  }
  if (LittleFS.exists("/index.html")) {
    File f = LittleFS.open("/index.html", "r");
    _server.streamFile(f, "text/html");
    f.close();
    return;
  }
  JsonDocument doc;
  doc["name"] = _settings->deviceName;
  doc["device"] = "Beymax";
  doc["version"] = AppConfig::FW_VERSION;
  doc["ip"] = _wifi ? _wifi->ipString() : "";
  doc["mode"] = (_wifi && _wifi->isConnected()) ? "sta" : "ap";
  doc["message"] = "Beymax API is running. Use /api/status or the web dashboard.";
  sendJson(200, doc);
}

void WebServerManager::handleWifiConfig() {
  sendCors();
  _server.send(200, "text/html", PORTAL_HTML);
}

void WebServerManager::handleWifiConfigPost() {
  String ssid = _server.arg("ssid");
  String pass = _server.arg("pass");
  ssid.trim();
  if (ssid.length() == 0 || ssid.length() > 32) {
    sendCors();
    _server.send(400, "text/plain", "Invalid SSID");
    return;
  }
  sendCors();
  _server.send(200, "text/html", PORTAL_OK_HTML);
  delay(100);
  _wifi->setCredentials(ssid, pass);
}

void WebServerManager::handleStatus() {
  JsonDocument doc;
  doc["device"] = _settings->deviceName;
  doc["version"] = AppConfig::FW_VERSION;
  doc["mood"] = moodName(_reaction->currentMood());
  doc["expression"] = moodName(_reaction->currentMood());
  doc["wifi"]["connected"] = _wifi->isConnected();
  doc["wifi"]["apMode"] = _wifi->isApMode();
  doc["wifi"]["ssid"] = _wifi->ssid();
  doc["wifi"]["ip"] = _wifi->ipString();
  doc["wifi"]["rssi"] = _wifi->rssi();
  doc["time"]["synced"] = _time->isSynced();
  doc["time"]["time"] = _time->timeString();
  doc["time"]["date"] = _time->dateString();
  doc["time"]["timezone"] = _settings->timezoneName;
  doc["time"]["posix"] = _settings->timezonePosix;
  doc["sensor"]["mpu"] = _sensors->state().mpuOk;
  doc["sensor"]["touch"] = _sensors->state().touchRaw;
  doc["sensor"]["ax"] = _sensors->state().ax;
  doc["sensor"]["ay"] = _sensors->state().ay;
  doc["sensor"]["az"] = _sensors->state().az;
  doc["sensor"]["pitch"] = _sensors->state().pitch;
  doc["sensor"]["roll"] = _sensors->state().roll;
  doc["uptimeMs"] = millis();
  sendJson(200, doc);
}

void WebServerManager::handleGetSettings() {
  JsonDocument doc;
  doc["deviceName"] = _settings->deviceName;
  doc["timezonePosix"] = _settings->timezonePosix;
  doc["timezoneName"] = _settings->timezoneName;
  doc["use24Hour"] = _settings->use24Hour;
  doc["showClock"] = _settings->showClock;
  doc["brightness"] = _settings->brightness;
  doc["animSpeed"] = _settings->animSpeed;
  doc["sensorSensitivity"] = _settings->sensorSensitivity;
  doc["idleSleepyMs"] = _settings->idleSleepyMs;
  doc["idleSleepMs"] = _settings->idleSleepMs;
  doc["enableTouch"] = _settings->enableTouch;
  doc["enableShake"] = _settings->enableShake;
  doc["enableTilt"] = _settings->enableTilt;
  doc["enableIdle"] = _settings->enableIdle;
  sendJson(200, doc);
}

void WebServerManager::handlePostSettings() {
  if (!_server.hasArg("plain")) {
    sendCors(); _server.send(400, "application/json", "{\"error\":\"missing body\"}"); return;
  }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, _server.arg("plain"));
  if (err) {
    sendCors(); _server.send(400, "application/json", "{\"error\":\"invalid json\"}"); return;
  }

  if (doc["deviceName"].is<const char*>()) {
    strlcpy(_settings->deviceName, doc["deviceName"] | _settings->deviceName, sizeof(_settings->deviceName));
  }
  if (doc["timezonePosix"].is<const char*>()) {
    strlcpy(_settings->timezonePosix, doc["timezonePosix"] | _settings->timezonePosix, sizeof(_settings->timezonePosix));
  }
  if (doc["timezoneName"].is<const char*>()) {
    strlcpy(_settings->timezoneName, doc["timezoneName"] | _settings->timezoneName, sizeof(_settings->timezoneName));
  }
  if (doc["use24Hour"].is<bool>()) _settings->use24Hour = doc["use24Hour"].as<bool>();
  if (doc["showClock"].is<bool>()) _settings->showClock = doc["showClock"].as<bool>();
  if (doc["brightness"].is<int>()) _settings->brightness = (uint8_t)constrain(doc["brightness"].as<int>(), 0, 255);
  if (doc["animSpeed"].is<int>()) _settings->animSpeed = (uint8_t)constrain(doc["animSpeed"].as<int>(), 10, 200);
  if (doc["sensorSensitivity"].is<int>()) _settings->sensorSensitivity = (uint8_t)constrain(doc["sensorSensitivity"].as<int>(), 20, 200);
  if (doc["idleSleepyMs"].is<unsigned long>()) _settings->idleSleepyMs = doc["idleSleepyMs"].as<uint32_t>();
  if (doc["idleSleepMs"].is<unsigned long>()) _settings->idleSleepMs = doc["idleSleepMs"].as<uint32_t>();
  if (doc["enableTouch"].is<bool>()) _settings->enableTouch = doc["enableTouch"].as<bool>();
  if (doc["enableShake"].is<bool>()) _settings->enableShake = doc["enableShake"].as<bool>();
  if (doc["enableTilt"].is<bool>()) _settings->enableTilt = doc["enableTilt"].as<bool>();
  if (doc["enableIdle"].is<bool>()) _settings->enableIdle = doc["enableIdle"].as<bool>();

  _settingsMgr->save(*_settings);
  _time->applySettings(*_settings);
  _reaction->setSettings(*_settings);

  // Apply brightness live
  // (display manager accessed via main; easier to just note: main applies on loop)

  JsonDocument res;
  res["ok"] = true;
  sendJson(200, res);
}

void WebServerManager::handlePostReaction() {
  if (!_server.hasArg("plain")) { sendCors(); _server.send(400, "application/json", "{\"error\":\"missing body\"}"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, _server.arg("plain"))) { sendCors(); _server.send(400, "application/json", "{\"error\":\"invalid json\"}"); return; }
  const char* g = doc["gesture"] | "";
  GestureEvent ev = GestureEvent::None;
  if (strcmp(g, "single_tap") == 0) ev = GestureEvent::SingleTap;
  else if (strcmp(g, "double_tap") == 0) ev = GestureEvent::DoubleTap;
  else if (strcmp(g, "long_press") == 0) ev = GestureEvent::LongPress;
  else if (strcmp(g, "repeated_taps") == 0) ev = GestureEvent::RepeatedTaps;
  else if (strcmp(g, "shake") == 0) ev = GestureEvent::Shake;
  else if (strcmp(g, "tilt_left") == 0) ev = GestureEvent::TiltLeft;
  else if (strcmp(g, "tilt_right") == 0) ev = GestureEvent::TiltRight;
  else if (strcmp(g, "tilt_forward") == 0) ev = GestureEvent::TiltForward;
  else if (strcmp(g, "tilt_back") == 0) ev = GestureEvent::TiltBack;
  else if (strcmp(g, "sudden_movement") == 0) ev = GestureEvent::SuddenMovement;
  else if (strcmp(g, "idle_sleepy") == 0) ev = GestureEvent::IdleSleepy;
  else if (strcmp(g, "idle_sleep") == 0) ev = GestureEvent::IdleSleep;
  else if (strcmp(g, "wake_up") == 0) ev = GestureEvent::WakeUp;

  if (ev == GestureEvent::None) { sendCors(); _server.send(400, "application/json", "{\"error\":\"unknown gesture\"}"); return; }
  _reaction->handleGesture(ev, millis());
  JsonDocument res; res["ok"] = true; res["gesture"] = g;
  sendJson(200, res);
}

void WebServerManager::handleTimeSync() {
  if (_timeSyncCb) _timeSyncCb();
  JsonDocument res; res["ok"] = true; res["synced"] = _time->isSynced();
  sendJson(200, res);
}

void WebServerManager::handleGetReactions() {
  JsonDocument doc;
  JsonArray arr = doc["reactions"].to<JsonArray>();
  auto add = [&](const char* id, const char* label, bool enabled) {
    JsonObject o = arr.add<JsonObject>();
    o["id"] = id; o["label"] = label; o["enabled"] = enabled;
  };
  add("single_tap", "Single tap -> Happy", _settings->enableTouch);
  add("double_tap", "Double tap -> Date", _settings->enableTouch);
  add("long_press", "Long press -> Affectionate", _settings->enableTouch);
  add("repeated_taps", "Repeated taps -> Excited", _settings->enableTouch);
  add("shake", "Shake -> Dizzy", _settings->enableShake);
  add("tilt_left", "Tilt left -> Curious", _settings->enableTilt);
  add("tilt_right", "Tilt right -> Curious", _settings->enableTilt);
  add("tilt_forward", "Tilt forward -> Confused", _settings->enableTilt);
  add("tilt_back", "Tilt back -> Surprised", _settings->enableTilt);
  add("sudden_movement", "Sudden movement -> Surprised", _settings->enableShake);
  add("idle_sleepy", "Idle -> Sleepy", _settings->enableIdle);
  add("idle_sleep", "Idle long -> Sleeping", _settings->enableIdle);
  sendJson(200, doc);
}

void WebServerManager::handlePostReactions() {
  // Simple toggle endpoint; maps to category enables
  if (!_server.hasArg("plain")) { sendCors(); _server.send(400, "application/json", "{\"error\":\"missing body\"}"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, _server.arg("plain"))) { sendCors(); _server.send(400, "application/json", "{\"error\":\"invalid json\"}"); return; }
  if (doc["enableTouch"].is<bool>()) _settings->enableTouch = doc["enableTouch"].as<bool>();
  if (doc["enableShake"].is<bool>()) _settings->enableShake = doc["enableShake"].as<bool>();
  if (doc["enableTilt"].is<bool>()) _settings->enableTilt = doc["enableTilt"].as<bool>();
  if (doc["enableIdle"].is<bool>()) _settings->enableIdle = doc["enableIdle"].as<bool>();
  _settingsMgr->save(*_settings);
  _reaction->setSettings(*_settings);
  JsonDocument res; res["ok"] = true; sendJson(200, res);
}

void WebServerManager::handleRestart() {
  JsonDocument res; res["ok"] = true; res["message"] = "restarting";
  sendJson(200, res);
  delay(200);
  if (_restartCb) _restartCb();
  else ESP.restart();
}

void WebServerManager::handleOtaInfo() {
  _ota->handleInfo(_server);
}

void WebServerManager::handleOtaUpload() {
  _ota->handleUpload(_server);
}

void WebServerManager::handleNotFound() {
  // Captive portal redirect
  if (_wifi && _wifi->portalActive()) {
    _server.sendHeader("Location", String("http://") + _wifi->ipString() + "/wifi", true);
    _server.send(302, "text/plain", "");
    return;
  }
  // Serve static assets from LittleFS
  String path = _server.uri();
  if (LittleFS.exists(path) && !path.endsWith("/")) {
    File f = LittleFS.open(path, "r");
    if (f && !f.isDirectory()) {
      const char* mime = "application/octet-stream";
      if (path.endsWith(".html")) mime = "text/html";
      else if (path.endsWith(".js")) mime = "application/javascript";
      else if (path.endsWith(".css")) mime = "text/css";
      else if (path.endsWith(".json")) mime = "application/json";
      else if (path.endsWith(".svg")) mime = "image/svg+xml";
      _server.streamFile(f, mime);
      f.close();
      return;
    }
  }
  sendCors();
  _server.send(404, "application/json", "{\"error\":\"not found\"}");
}
