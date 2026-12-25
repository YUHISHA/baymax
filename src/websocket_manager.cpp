#include "websocket_manager.h"

WebSocketManager* WebSocketManager::_instance = nullptr;

void WebSocketManager::begin(uint16_t port, SettingsManager& settingsMgr, DeviceSettings& settings,
                             ReactionEngine& reaction, SensorManager& sensors, TimeManager& timeMgr,
                             WifiManager& wifi) {
  _settingsMgr = &settingsMgr;
  _settings = &settings;
  _reaction = &reaction;
  _sensors = &sensors;
  _time = &timeMgr;
  _wifi = &wifi;
  _instance = this;
  _ws.begin();
  _ws.onEvent(onWsEvent);
  _ws.enableHeartbeat(15000, 3000, 2);
  Serial.printf("[WS] WebSocket server started on port %u\n", port);
}

void WebSocketManager::onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (!_instance) return;
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("[WS] client %u disconnected\n", num);
      break;
    case WStype_CONNECTED:
      Serial.printf("[WS] client %u connected\n", num);
      _instance->broadcastStatus();
      break;
    case WStype_TEXT:
      _instance->handleText(num, payload, length);
      break;
    case WStype_ERROR:
    case WStype_BIN:
    case WStype_FRAGMENT_TEXT_START:
    case WStype_FRAGMENT_BIN_START:
    case WStype_FRAGMENT:
    case WStype_FRAGMENT_FIN:
    case WStype_PING:
    case WStype_PONG:
      break;
  }
}

void WebSocketManager::handleText(uint8_t num, const uint8_t* payload, size_t length) {
  if (length == 0 || length > 2048) return;
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) {
    _ws.sendTXT(num, "{\"type\":\"error\",\"message\":\"invalid json\"}");
    return;
  }
  const char* cmd = doc["cmd"] | "";

  if (strcmp(cmd, "ping") == 0) {
    _ws.sendTXT(num, "{\"type\":\"pong\"}");
    return;
  }
  if (strcmp(cmd, "get_status") == 0) {
    broadcastStatus();
    return;
  }
  if (strcmp(cmd, "trigger") == 0 && _gestureCb) {
    const char* g = doc["gesture"] | "";
    struct Map { const char* key; GestureEvent ev; };
    static const Map maps[] = {
      {"single_tap", GestureEvent::SingleTap},
      {"double_tap", GestureEvent::DoubleTap},
      {"long_press", GestureEvent::LongPress},
      {"repeated_taps", GestureEvent::RepeatedTaps},
      {"shake", GestureEvent::Shake},
      {"tilt_left", GestureEvent::TiltLeft},
      {"tilt_right", GestureEvent::TiltRight},
      {"tilt_forward", GestureEvent::TiltForward},
      {"tilt_back", GestureEvent::TiltBack},
      {"sudden_movement", GestureEvent::SuddenMovement},
      {"idle_sleepy", GestureEvent::IdleSleepy},
      {"idle_sleep", GestureEvent::IdleSleep},
      {"wake_up", GestureEvent::WakeUp},
    };
    for (const auto& m : maps) {
      if (strcmp(g, m.key) == 0) {
        _gestureCb(m.ev);
        return;
      }
    }
    _ws.sendTXT(num, "{\"type\":\"error\",\"message\":\"unknown gesture\"}");
    return;
  }
  if (strcmp(cmd, "restart") == 0 && _restartCb) {
    _ws.sendTXT(num, "{\"type\":\"event\",\"kind\":\"restarting\"}");
    _restartCb();
    return;
  }
  _ws.sendTXT(num, "{\"type\":\"error\",\"message\":\"unknown command\"}");
}

void WebSocketManager::broadcastEvent(const char* kind, const char* payload) {
  JsonDocument doc;
  doc["type"] = "event";
  doc["kind"] = kind;
  doc["ts"] = millis();
  if (payload && payload[0]) {
    doc["data"] = payload;
  }
  String out;
  serializeJson(doc, out);
  _ws.broadcastTXT(out);
}

void WebSocketManager::broadcastStatus() {
  if (_ws.connectedClients() == 0) return;
  JsonDocument doc;
  doc["type"] = "status";
  doc["device"] = _settings->deviceName;
  doc["version"] = AppConfig::FW_VERSION;
  doc["mood"] = moodName(_reaction->currentMood());
  doc["expression"] = moodName(_reaction->currentMood());
  doc["lastEvent"] = gestureName(_reaction->lastEvent());
  doc["uptimeMs"] = millis();
  doc["wifi"]["connected"] = _wifi->isConnected();
  doc["wifi"]["apMode"] = _wifi->isApMode();
  doc["wifi"]["ssid"] = _wifi->ssid();
  doc["wifi"]["ip"] = _wifi->ipString();
  doc["wifi"]["rssi"] = _wifi->rssi();
  doc["time"]["synced"] = _time->isSynced();
  doc["time"]["time"] = _time->timeString();
  doc["time"]["date"] = _time->dateString();
  doc["sensor"]["mpu"] = _sensors->state().mpuOk;
  doc["sensor"]["touch"] = _sensors->state().touchRaw;
  doc["sensor"]["ax"] = _sensors->state().ax;
  doc["sensor"]["ay"] = _sensors->state().ay;
  doc["sensor"]["az"] = _sensors->state().az;
  doc["sensor"]["pitch"] = _sensors->state().pitch;
  doc["sensor"]["roll"] = _sensors->state().roll;
  doc["clients"] = _ws.connectedClients();

  String out;
  serializeJson(doc, out);
  _ws.broadcastTXT(out);
}

int WebSocketManager::clientCount() {
  return _ws.connectedClients();
}

void WebSocketManager::loop(uint32_t nowMs) {
  _ws.loop();
  // Emit expression change immediately
  uint8_t moodVal = (uint8_t)_reaction->currentMood();
  if (moodVal != _lastMood) {
    if (_lastMood != 255) {
      JsonDocument doc;
      doc["type"] = "expression";
      doc["expression"] = moodName(_reaction->currentMood());
      doc["ts"] = nowMs;
      String out;
      serializeJson(doc, out);
      _ws.broadcastTXT(out);
    }
    _lastMood = moodVal;
  }
  // Periodic status stream (2 Hz)
  if ((nowMs - _lastBroadcastMs) >= 500) {
    _lastBroadcastMs = nowMs;
    broadcastStatus();
  }
}
