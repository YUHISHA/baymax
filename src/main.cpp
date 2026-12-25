#include <Arduino.h>
#include <Wire.h>
#include <LittleFS.h>

#include "config.h"
#include "types.h"
#include "display_manager.h"
#include "sensor_manager.h"
#include "reaction_engine.h"
#include "time_manager.h"
#include "settings_manager.h"
#include "wifi_manager.h"
#include "web_server.h"
#include "websocket_manager.h"
#include "ota_manager.h"

static DisplayManager displayMgr;
static SensorManager sensorMgr;
static ReactionEngine reaction;
static TimeManager timeMgr;
static SettingsManager settingsMgr;
static WifiManager wifiMgr;
static WebServerManager webMgr;
static WebSocketManager wsMgr;
static OtaManager otaMgr;

static DeviceSettings settings;

static uint32_t lastDisplayMs = 0;
static uint32_t lastSensorMs = 0;
static uint32_t lastReactionMs = 0;
static uint32_t lastStatusLogMs = 0;
static bool ntpSyncedOnce = false;

static const char* noticeForGesture(GestureEvent g) {
  switch (g) {
    case GestureEvent::SingleTap: return "tap: happy";
    case GestureEvent::DoubleTap: return "tap: date";
    case GestureEvent::LongPress: return "hold: <3";
    case GestureEvent::RepeatedTaps: return "taps: excited!";
    case GestureEvent::Shake: return "shake!";
    case GestureEvent::SuddenMovement: return "whoa!";
    case GestureEvent::TiltLeft: return "tilt left";
    case GestureEvent::TiltRight: return "tilt right";
    case GestureEvent::TiltForward: return "tilt fwd";
    case GestureEvent::TiltBack: return "tilt back";
    default: return nullptr;
  }
}

static void doTimeSync() {
  if (wifiMgr.isConnected()) {
    timeMgr.syncNtp(8000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("=== Beymax boot ===");
  Serial.printf("FW: %s\n", AppConfig::FW_VERSION);

  // Defaults
  strncpy(settings.deviceName, AppConfig::DEVICE_NAME, sizeof(settings.deviceName) - 1);
  strncpy(settings.timezonePosix, AppConfig::DEFAULT_TZ, sizeof(settings.timezonePosix) - 1);
  strncpy(settings.timezoneName, AppConfig::TZ_NAME, sizeof(settings.timezoneName) - 1);
  settings.use24Hour = AppConfig::DEFAULT_24H;

  // Settings (NVS)
  settingsMgr.begin();
  settingsMgr.load(settings);

  // I2C
  Wire.begin(Pins::I2C_SDA, Pins::I2C_SCL);
  Wire.setClock(400000);
  Serial.printf("[I2C] SDA=%u SCL=%u\n", Pins::I2C_SDA, Pins::I2C_SCL);

  // Scan I2C bus for visibility
  Serial.println("[I2C] scan:");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  - found 0x%02X\n", addr);
    }
  }

  // Display
  if (!displayMgr.begin()) {
    Serial.println("[DISPLAY] init failed (no display detected)");
  } else {
    Serial.printf("[DISPLAY] ready (%s)\n", displayMgr.driverName());
    displayMgr.setBrightness(settings.brightness);
  }

  // Sensors
  sensorMgr.begin();
  sensorMgr.setSensitivity(settings.sensorSensitivity);

  // Time
  timeMgr.begin(settings);

  // Reaction engine
  reaction.begin();
  reaction.setSettings(settings);

  // Wi-Fi (starts STA connect or AP portal)
  wifiMgr.begin(settings);

  // LittleFS (web dashboard assets)
  if (!LittleFS.begin(true)) {
    Serial.println("[FS] LittleFS mount failed");
  } else {
    Serial.println("[FS] LittleFS mounted");
  }

  // OTA (rollback validation)
  otaMgr.begin();

  // Web server
  webMgr.begin(settingsMgr, settings, wifiMgr, reaction, sensorMgr, timeMgr, otaMgr);
  webMgr.setTimeSyncCallback(doTimeSync);
  webMgr.setRestartCallback([]() { ESP.restart(); });

  // WebSocket live stream
  wsMgr.begin(81, settingsMgr, settings, reaction, sensorMgr, timeMgr, wifiMgr);
  wsMgr.setGestureCallback([](GestureEvent g) { reaction.handleGesture(g, millis()); });
  wsMgr.setRestartCallback([]() { ESP.restart(); });
  otaMgr.setEventCallback([](const char* kind, const char* data) { wsMgr.broadcastEvent(kind, data); });

  Serial.println("[BOOT] Ready.");
}

void loop() {
  uint32_t now = millis();

  // Wi-Fi management
  wifiMgr.loop(now);

  // Sync NTP once after Wi-Fi connects
  if (wifiMgr.isConnected() && !ntpSyncedOnce) {
    // small delay after connect for network to settle
    static uint32_t connectedSince = 0;
    if (connectedSince == 0) connectedSince = now;
    if (now - connectedSince > 1500) {
      ntpSyncedOnce = true;
      timeMgr.syncNtp(8000);
    }
  }
  if (!wifiMgr.isConnected()) {
    ntpSyncedOnce = false;
  }

  // Web server + WebSocket
  webMgr.loop();
  wsMgr.loop(now);

  // Sensor sampling
  if (now - lastSensorMs >= AppConfig::SENSOR_SAMPLE_MS) {
    lastSensorMs = now;
    sensorMgr.update(now);
    GestureEvent g = sensorMgr.consumeGesture();
    if (g != GestureEvent::None) {
      Serial.printf("[EVENT] %s\n", gestureName(g));
      reaction.handleGesture(g, now);
      wsMgr.broadcastEvent("gesture", gestureName(g));
    }
  }

  // Reaction engine tick
  if (now - lastReactionMs >= AppConfig::REACTION_TICK_MS) {
    lastReactionMs = now;
    reaction.update(now);
  }

  // Display render
  if (now - lastDisplayMs >= AppConfig::DISPLAY_FPS_MS) {
    lastDisplayMs = now;
    displayMgr.update(now);
    displayMgr.setBrightness(settings.brightness);

    const char* notice = nullptr;
    uint32_t age = now - reaction.lastEventMs();
    if (reaction.lastEventMs() != 0 && age < 1500) {
      notice = noticeForGesture(reaction.lastEvent());
    } else if (wifiMgr.isApMode()) {
      notice = "AP: Beymax-Setup";
    } else if (!wifiMgr.isConnected() && wifiMgr.hasCredentials()) {
      notice = "WiFi connecting...";
    }

    String t = timeMgr.timeString();
    String d = timeMgr.dateString();
    bool showDate = reaction.consumeShowDate();
    displayMgr.render(reaction.face(), settings.showClock, t, d, showDate, notice);
  }

  // Periodic status log
  if (now - lastStatusLogMs >= 5000) {
    lastStatusLogMs = now;
    const SensorState& st = sensorMgr.state();
    Serial.printf("[STAT] mood=%s wifi=%s ip=%s mpu=%d touch=%d ax=%.2f ay=%.2f az=%.2f pitch=%.1f roll=%.1f\n",
                  moodName(reaction.currentMood()),
                  wifiMgr.isConnected() ? "up" : (wifiMgr.isApMode() ? "ap" : "down"),
                  wifiMgr.ipString().c_str(),
                  st.mpuOk ? 1 : 0,
                  st.touchRaw ? 1 : 0,
                  st.ax, st.ay, st.az, st.pitch, st.roll);
  }

  delay(1);
}
