#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <MPU6050_light.h>
#include "config.h"
#include "types.h"

class SensorManager {
 public:
  bool begin();
  void update(uint32_t nowMs);

  // touch events (edge-triggered; call consume to clear)
  bool consumeSingleTap();
  bool consumeDoubleTap();
  bool consumeLongPress();
  bool consumeRepeatedTaps();

  const SensorState& state() const { return _state; }
  GestureEvent lastGesture() const { return _lastGesture; }
  void clearGesture() { _lastGesture = GestureEvent::None; }
  GestureEvent consumeGesture();

  void setSensitivity(uint8_t percent) { _sensitivity = percent; }

 private:
  void updateTouch(uint32_t nowMs);
  void updateMpu(uint32_t nowMs);
  void emitGesture(GestureEvent g, uint32_t nowMs);

  MPU6050 _mpu{Wire};
  SensorState _state;
  GestureEvent _lastGesture = GestureEvent::None;
  uint32_t _lastSampleMs = 0;

  // touch
  bool _touchStable = false;
  bool _touchLastRaw = false;
  uint32_t _touchDebounceMs = 0;
  uint32_t _touchDownMs = 0;
  uint32_t _lastTapMs = 0;
  uint8_t _tapCount = 0;
  bool _longFired = false;
  bool _singleTapPending = false;
  bool _doubleTapPending = false;
  bool _longPressPending = false;
  bool _repeatedPending = false;

  // mpu
  float _lastAx = 0, _lastAy = 0, _lastAz = 1;
  uint32_t _shakeWindowStart = 0;
  uint8_t _shakeCount = 0;
  uint32_t _lastGestureMs = 0;
  uint8_t _sensitivity = 100;
  bool _mpuReady = false;
};
