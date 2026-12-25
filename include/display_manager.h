#pragma once

#include <Arduino.h>
#include <U8g2lib.h>
#include "config.h"
#include "types.h"

class DisplayManager {
 public:
  bool begin();
  void setBrightness(uint8_t value);
  void update(uint32_t nowMs);
  void render(const FaceState& face, bool showClock, const String& timeStr, const String& dateStr, bool showDateOverlay, const char* notice = nullptr);

  bool isReady() const { return _ready; }
  const char* driverName() const { return _driverName; }

 private:
  void drawFace(const FaceState& face, int16_t cx, int16_t cy);
  void drawEye(int16_t x, int16_t y, int16_t w, int16_t h, const FaceState& face, bool left);
  void drawMouth(int16_t cx, int16_t cy, float curve);
  void drawDizzyEyes(int16_t cx, int16_t cy, uint32_t nowMs);
  void drawHeart(int16_t x, int16_t y, int16_t s);
  void drawZzz(int16_t x, int16_t y, uint32_t nowMs);
  void drawClockOverlay(const String& timeStr, const String& dateStr, bool showDateOverlay, const char* notice);
  void detectDriver();

  U8G2* _u8g2 = nullptr;
  bool _ready = false;
  const char* _driverName = "unknown";
  uint32_t _lastBlinkMs = 0;
  uint32_t _nextBlinkMs = 3000;
  float _blinkAmount = 0.0f; // 0 open, 1 closed
  bool _blinking = false;
};
