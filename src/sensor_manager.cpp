#include "sensor_manager.h"

bool SensorManager::begin() {
  pinMode(Pins::TOUCH, INPUT);

  // Wire is initialized in main.
  // Probe MPU6050
  Wire.beginTransmission(I2CAddr::MPU6050);
  uint8_t err = Wire.endTransmission();
  if (err != 0) {
    Serial.printf("[SENSOR] MPU6050 not found at 0x%02X (err %u)\n", I2CAddr::MPU6050, err);
    _mpuReady = false;
    _state.mpuOk = false;
    return true; // still allow touch-only operation
  }

  byte status = _mpu.begin();
  Serial.printf("[SENSOR] MPU6050 begin status=%u\n", status);
  if (status != 0) {
    _mpuReady = false;
    _state.mpuOk = false;
    return true;
  }
  Serial.println("[SENSOR] Calibrating MPU6050, keep device still...");
  delay(1000);
  _mpu.calcOffsets(true, true); // gyro + accel
  _mpuReady = true;
  _state.mpuOk = true;
  Serial.println("[SENSOR] MPU6050 ready");
  return true;
}

static float applySens(float value, uint8_t sensPercent) {
  // higher sensitivity => lower threshold multiplier (more sensitive)
  float factor = 100.0f / (float)max((uint8_t)20, sensPercent);
  return value * factor;
}

void SensorManager::update(uint32_t nowMs) {
  if (nowMs - _lastSampleMs < AppConfig::SENSOR_SAMPLE_MS) return;
  _lastSampleMs = nowMs;
  updateTouch(nowMs);
  updateMpu(nowMs);
}

void SensorManager::updateTouch(uint32_t nowMs) {
  bool raw = digitalRead(Pins::TOUCH) == HIGH; // active high assumed
  _state.touchRaw = raw;

  if (raw != _touchLastRaw) {
    _touchDebounceMs = nowMs;
    _touchLastRaw = raw;
  }
  if ((nowMs - _touchDebounceMs) < AppConfig::TOUCH_DEBOUNCE_MS) return;

  if (raw != _touchStable) {
    _touchStable = raw;
    if (_touchStable) {
      // touch down
      _touchDownMs = nowMs;
      _longFired = false;
    } else {
      // touch release
      uint32_t held = nowMs - _touchDownMs;
      if (!_longFired) {
        if (held < AppConfig::LONG_TOUCH_MS) {
          // candidate tap
          if (_tapCount > 0 && (nowMs - _lastTapMs) <= AppConfig::DOUBLE_TOUCH_WINDOW_MS) {
            _tapCount++;
          } else {
            _tapCount = 1;
          }
          _lastTapMs = nowMs;
        }
      }
    }
  }

  // long press fire while held
  if (_touchStable && !_longFired) {
    if ((nowMs - _touchDownMs) >= AppConfig::LONG_TOUCH_MS) {
      _longFired = true;
      _tapCount = 0; // cancel tap sequence
      _longPressPending = true;
      emitGesture(GestureEvent::LongPress, nowMs);
    }
  }

  // resolve tap sequence after window
  if (!_touchStable && _tapCount > 0 && (nowMs - _lastTapMs) > AppConfig::DOUBLE_TOUCH_WINDOW_MS) {
    if (_tapCount == 1) {
      _singleTapPending = true;
      emitGesture(GestureEvent::SingleTap, nowMs);
    } else if (_tapCount == 2) {
      _doubleTapPending = true;
      emitGesture(GestureEvent::DoubleTap, nowMs);
    } else {
      _repeatedPending = true;
      emitGesture(GestureEvent::RepeatedTaps, nowMs);
    }
    _tapCount = 0;
  }
}

void SensorManager::updateMpu(uint32_t nowMs) {
  if (!_mpuReady) return;
  _mpu.update();
  _state.ax = _mpu.getAccX();
  _state.ay = _mpu.getAccY();
  _state.az = _mpu.getAccZ();
  _state.gx = _mpu.getGyroX();
  _state.gy = _mpu.getGyroY();
  _state.gz = _mpu.getGyroZ();
  _state.pitch = _mpu.getAngleX();
  _state.roll = _mpu.getAngleY();

  float dx = fabs(_state.ax - _lastAx);
  float dy = fabs(_state.ay - _lastAy);
  float dz = fabs(_state.az - _lastAz);
  float delta = dx + dy + dz;
  _lastAx = _state.ax; _lastAy = _state.ay; _lastAz = _state.az;

  float shakeThresh = applySens(AppConfig::SHAKE_G_DELTA, _sensitivity);
  float suddenThresh = applySens(AppConfig::SUDDEN_DELTA, _sensitivity);
  float tiltThresh = applySens(AppConfig::TILT_ANGLE_DEG, _sensitivity);

  // Shake detection: count spikes within window
  if (delta > shakeThresh) {
    if (_shakeWindowStart == 0 || (nowMs - _shakeWindowStart) > AppConfig::SHAKE_WINDOW_MS) {
      _shakeWindowStart = nowMs;
      _shakeCount = 1;
    } else {
      _shakeCount++;
    }
    if (_shakeCount >= AppConfig::SHAKE_COUNT_TRIGGER) {
      emitGesture(GestureEvent::Shake, nowMs);
      _shakeCount = 0;
      _shakeWindowStart = 0;
      return;
    }
  } else {
    if (_shakeWindowStart != 0 && (nowMs - _shakeWindowStart) > AppConfig::SHAKE_WINDOW_MS) {
      _shakeWindowStart = 0;
      _shakeCount = 0;
    }
  }

  // Sudden movement (single big delta but not shake sequence)
  if (delta > suddenThresh) {
    emitGesture(GestureEvent::SuddenMovement, nowMs);
    return;
  }

  // Tilt detection (based on angles). Only emit when clearly tilted.
  // Roll: left/right, Pitch: forward/back (depends on mounting; can be tuned)
  if (_state.roll > tiltThresh) {
    emitGesture(GestureEvent::TiltRight, nowMs);
  } else if (_state.roll < -tiltThresh) {
    emitGesture(GestureEvent::TiltLeft, nowMs);
  } else if (_state.pitch > tiltThresh) {
    emitGesture(GestureEvent::TiltForward, nowMs);
  } else if (_state.pitch < -tiltThresh) {
    emitGesture(GestureEvent::TiltBack, nowMs);
  }
}

void SensorManager::emitGesture(GestureEvent g, uint32_t nowMs) {
  // cooldown for motion gestures (not touch taps which are discrete)
  bool motion = (g == GestureEvent::Shake || g == GestureEvent::SuddenMovement ||
                 g == GestureEvent::TiltLeft || g == GestureEvent::TiltRight ||
                 g == GestureEvent::TiltForward || g == GestureEvent::TiltBack);
  if (motion) {
    uint32_t cooldown = AppConfig::GESTURE_COOLDOWN_MS;
    // make tilt less spammy
    if (g == GestureEvent::TiltLeft || g == GestureEvent::TiltRight ||
        g == GestureEvent::TiltForward || g == GestureEvent::TiltBack) {
      cooldown = 800;
    }
    if ((nowMs - _lastGestureMs) < cooldown) return;
    _lastGestureMs = nowMs;
  }
  _lastGesture = g;
}

GestureEvent SensorManager::consumeGesture() {
  GestureEvent g = _lastGesture;
  _lastGesture = GestureEvent::None;
  return g;
}

bool SensorManager::consumeSingleTap() { bool v = _singleTapPending; _singleTapPending = false; return v; }
bool SensorManager::consumeDoubleTap() { bool v = _doubleTapPending; _doubleTapPending = false; return v; }
bool SensorManager::consumeLongPress() { bool v = _longPressPending; _longPressPending = false; return v; }
bool SensorManager::consumeRepeatedTaps() { bool v = _repeatedPending; _repeatedPending = false; return v; }
