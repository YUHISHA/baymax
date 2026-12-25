#include "display_manager.h"
#include <Wire.h>

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2_sh1106(U8G2_R0, U8X8_PIN_NONE);
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2_ssd1306(U8G2_R0, U8X8_PIN_NONE);

static bool probeI2C(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void DisplayManager::detectDriver() {
  // Try configured default first, but verify device responds on I2C.
  // Many 1.3" OLEDs are SH1106 at 0x3C.
  bool sh1106Present = probeI2C(I2CAddr::OLED);
  if (!sh1106Present) {
    _driverName = "no-oled-at-0x3C";
    return;
  }
  if (DisplayConfig::USE_SH1106) {
    _u8g2 = &u8g2_sh1106;
    _driverName = "SH1106";
  } else {
    _u8g2 = &u8g2_ssd1306;
    _driverName = "SSD1306";
  }
}

bool DisplayManager::begin() {
  detectDriver();
  if (!_u8g2) return false;
  _u8g2->begin();
  _u8g2->setContrast(200);
  _u8g2->clearBuffer();
  _u8g2->setFont(u8g2_font_6x10_tf);
  _u8g2->drawStr(10, 28, "Beymax booting...");
  _u8g2->drawStr(10, 44, _driverName);
  _u8g2->sendBuffer();
  _ready = true;
  _lastBlinkMs = millis();
  _nextBlinkMs = 2000 + random(0, 2500);
  return true;
}

void DisplayManager::setBrightness(uint8_t value) {
  if (!_ready || !_u8g2) return;
  _u8g2->setContrast(value);
}

void DisplayManager::update(uint32_t nowMs) {
  if (!_ready) return;
  // Blink state machine
  if (!_blinking && (nowMs - _lastBlinkMs >= _nextBlinkMs)) {
    _blinking = true;
    _blinkAmount = 0.0f;
  }
  if (_blinking) {
    // fast close-open blink over ~180ms
    uint32_t t = nowMs - _lastBlinkMs - _nextBlinkMs;
    float p = (float)t / 180.0f;
    if (p < 0.5f) _blinkAmount = p * 2.0f;
    else if (p < 1.0f) _blinkAmount = (1.0f - p) * 2.0f;
    else {
      _blinking = false;
      _blinkAmount = 0.0f;
      _lastBlinkMs = nowMs;
      _nextBlinkMs = 1800 + random(0, 3000);
    }
  }
}

void DisplayManager::drawHeart(int16_t x, int16_t y, int16_t s) {
  // simple pixel heart using circles/triangle
  _u8g2->drawDisc(x - s/2, y, s/2);
  _u8g2->drawDisc(x + s/2, y, s/2);
  _u8g2->drawTriangle(x - s, y, x + s, y, x, y + s + 2);
}

void DisplayManager::drawZzz(int16_t x, int16_t y, uint32_t nowMs) {
  _u8g2->setFont(u8g2_font_6x10_tf);
  int phase = (nowMs / 400) % 3;
  for (int i = 0; i < 3; i++) {
    int o = (i + phase) % 3;
    int yy = y - o * 8 - ((nowMs / 200) % 4);
    int xx = x + o * 6;
    char buf[2] = {'Z', 0};
    _u8g2->drawStr(xx, yy, buf);
  }
}

void DisplayManager::drawMouth(int16_t cx, int16_t cy, float curve) {
  // curve: -1 frown, 0 neutral, 1 smile
  int w = 18;
  if (fabs(curve) < 0.15f) {
    _u8g2->drawHLine(cx - w/2, cy, w);
    return;
  }
  int steps = 12;
  for (int i = 0; i < steps; i++) {
    float t1 = (float)i / steps;
    float t2 = (float)(i + 1) / steps;
    int x1 = cx - w/2 + (int)(t1 * w);
    int x2 = cx - w/2 + (int)(t2 * w);
    float y1n = (t1 - 0.5f) * 2.0f;
    float y2n = (t2 - 0.5f) * 2.0f;
    int y1 = cy - (int)((1.0f - y1n * y1n) * curve * 6.0f);
    int y2 = cy - (int)((1.0f - y2n * y2n) * curve * 6.0f);
    _u8g2->drawLine(x1, y1, x2, y2);
  }
  // for open happy mouth add a little lower line
  if (curve > 0.7f) {
    for (int i = 0; i < steps; i++) {
      float t1 = (float)i / steps;
      float t2 = (float)(i + 1) / steps;
      int x1 = cx - w/2 + (int)(t1 * w);
      int x2 = cx - w/2 + (int)(t2 * w);
      float y1n = (t1 - 0.5f) * 2.0f;
      float y2n = (t2 - 0.5f) * 2.0f;
      int y1 = cy - (int)((1.0f - y1n * y1n) * curve * 2.0f);
      int y2 = cy - (int)((1.0f - y2n * y2n) * curve * 2.0f);
      _u8g2->drawLine(x1, y1, x2, y2);
    }
  }
}

void DisplayManager::drawDizzyEyes(int16_t cx, int16_t cy, uint32_t nowMs) {
  // spiral eyes
  for (int side = -1; side <= 1; side += 2) {
    int ex = cx + side * 22;
    int ey = cy - 4;
    float rot = (nowMs % 1000) * 0.00628318f; // 2pi per sec
    for (int i = 0; i < 18; i++) {
      float a = rot + i * 0.45f;
      float r = 1.5f + i * 0.45f;
      int x = ex + (int)(cosf(a) * r);
      int y = ey + (int)(sinf(a) * r);
      _u8g2->drawPixel(x, y);
    }
  }
  // stars around
  int starPhase = (nowMs / 150) % 4;
  for (int i = 0; i < 3; i++) {
    int sx = cx - 40 + i * 40 + ((i == 1) ? 0 : -5);
    int sy = cy - 22 + ((i + starPhase) % 2) * 6;
    _u8g2->drawLine(sx - 3, sy, sx + 3, sy);
    _u8g2->drawLine(sx, sy - 3, sx, sy + 3);
    _u8g2->drawPixel(sx - 1, sy - 1);
    _u8g2->drawPixel(sx + 1, sy - 1);
    _u8g2->drawPixel(sx - 1, sy + 1);
    _u8g2->drawPixel(sx + 1, sy + 1);
  }
}

void DisplayManager::drawEye(int16_t x, int16_t y, int16_t w, int16_t h, const FaceState& face, bool left) {
  float open = face.eyeOpenness;
  // apply blink
  float blink = _blinkAmount;
  float finalOpen = open * (1.0f - blink);
  if (finalOpen < 0.05f) {
    // closed eye line
    _u8g2->drawHLine(x - w/2, y, w);
    if (face.mood == Mood::Happy) {
      // happy upward curve
      _u8g2->drawPixel(x - w/2, y - 1);
      _u8g2->drawPixel(x + w/2, y - 1);
      _u8g2->drawPixel(x - w/2 + 1, y - 2);
      _u8g2->drawPixel(x + w/2 - 1, y - 2);
    }
    return;
  }

  if (face.heartEyes) {
    drawHeart(x, y, 6);
    return;
  }

  int eh = max(2, (int)(h * finalOpen));
  int ey = y - eh / 2;
  // eye outline
  _u8g2->drawRFrame(x - w/2, ey, w, eh, 3);
  // pupil
  int px = x + (int)(face.eyeOffsetX * (w / 4));
  int py = y + (int)(face.eyeOffsetY * (eh / 4));
  int pr = max(2, w / 4);
  _u8g2->drawDisc(px, py, pr);
  // highlight
  _u8g2->setDrawColor(0);
  _u8g2->drawPixel(px - 1, py - 1);
  _u8g2->setDrawColor(1);

  // mood-specific lids
  if (face.mood == Mood::Angry) {
    if (left) _u8g2->drawLine(x - w/2, ey - 2, x + w/2, ey + 2);
    else      _u8g2->drawLine(x - w/2, ey + 2, x + w/2, ey - 2);
  } else if (face.mood == Mood::Sad) {
    if (left) _u8g2->drawLine(x - w/2, ey + 2, x + w/2, ey - 1);
    else      _u8g2->drawLine(x - w/2, ey - 1, x + w/2, ey + 2);
  } else if (face.mood == Mood::Sleepy || face.mood == Mood::Sleeping) {
    int lid = (int)(eh * 0.55f);
    _u8g2->setDrawColor(0);
    _u8g2->drawBox(x - w/2 - 1, ey - 1, w + 2, lid);
    _u8g2->setDrawColor(1);
    _u8g2->drawHLine(x - w/2, ey + lid - 1, w);
  }
}

void DisplayManager::drawFace(const FaceState& face, int16_t cx, int16_t cy) {
  if (face.dizzy) {
    drawDizzyEyes(cx, cy, millis());
  } else {
    drawEye(cx - 22, cy - 4, 18, 14, face, true);
    drawEye(cx + 22, cy - 4, 18, 14, face, false);
  }
  // mouth
  drawMouth(cx, cy + 18, face.mouthCurve);

  // extras
  if (face.mood == Mood::Surprised) {
    // small "o" mouth overlay
    _u8g2->drawCircle(cx, cy + 20, 4);
  } else if (face.mood == Mood::Confused) {
    _u8g2->setFont(u8g2_font_6x10_tf);
    _u8g2->drawStr(cx + 30, cy - 10, "?");
  } else if (face.mood == Mood::Excited) {
    // sparkles
    _u8g2->drawLine(cx - 46, cy - 18, cx - 42, cy - 18);
    _u8g2->drawLine(cx - 44, cy - 20, cx - 44, cy - 16);
    _u8g2->drawLine(cx + 42, cy - 18, cx + 46, cy - 18);
    _u8g2->drawLine(cx + 44, cy - 20, cx + 44, cy - 16);
  }
  if (face.showZzz) {
    drawZzz(cx + 28, cy - 10, millis());
  }
}

void DisplayManager::drawClockOverlay(const String& timeStr, const String& dateStr, bool showDateOverlay, const char* notice) {
  _u8g2->setFont(u8g2_font_6x10_tf);
  if (showDateOverlay) {
    _u8g2->setDrawColor(0);
    _u8g2->drawBox(10, 14, 108, 36);
    _u8g2->setDrawColor(1);
    _u8g2->drawFrame(10, 14, 108, 36);
    _u8g2->setFont(u8g2_font_6x12_tf);
    int tw = _u8g2->getStrWidth(timeStr.c_str());
    _u8g2->drawStr(64 - tw/2, 30, timeStr.c_str());
    _u8g2->setFont(u8g2_font_6x10_tf);
    int dw = _u8g2->getStrWidth(dateStr.c_str());
    _u8g2->drawStr(64 - dw/2, 44, dateStr.c_str());
  } else {
    // small time at top right
    int tw = _u8g2->getStrWidth(timeStr.c_str());
    _u8g2->drawStr(128 - tw - 2, 9, timeStr.c_str());
  }
  if (notice && notice[0]) {
    _u8g2->setFont(u8g2_font_5x7_tf);
    _u8g2->drawStr(2, 64, notice);
  }
}

void DisplayManager::render(const FaceState& face, bool showClock, const String& timeStr, const String& dateStr, bool showDateOverlay, const char* notice) {
  if (!_ready || !_u8g2) return;
  _u8g2->clearBuffer();
  drawFace(face, 64, 34);
  if (showClock) drawClockOverlay(timeStr, dateStr, showDateOverlay, notice);
  _u8g2->sendBuffer();
}
