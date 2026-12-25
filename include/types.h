#pragma once

#include <Arduino.h>

enum class Mood : uint8_t {
  Neutral = 0,
  Happy,
  Sad,
  Angry,
  Surprised,
  Confused,
  Sleepy,
  Excited,
  Dizzy,
  Curious,
  Affectionate,
  Sleeping
};

struct MoodInfo {
  Mood mood;
  const char* name;
  uint8_t priority; // higher = more important
};

inline const char* moodName(Mood m) {
  switch (m) {
    case Mood::Neutral: return "neutral";
    case Mood::Happy: return "happy";
    case Mood::Sad: return "sad";
    case Mood::Angry: return "angry";
    case Mood::Surprised: return "surprised";
    case Mood::Confused: return "confused";
    case Mood::Sleepy: return "sleepy";
    case Mood::Excited: return "excited";
    case Mood::Dizzy: return "dizzy";
    case Mood::Curious: return "curious";
    case Mood::Affectionate: return "affectionate";
    case Mood::Sleeping: return "sleeping";
    default: return "unknown";
  }
}

inline uint8_t moodPriority(Mood m) {
  switch (m) {
    case Mood::Dizzy: return 90;       // shake reaction
    case Mood::Surprised: return 85;   // sudden movement
    case Mood::Angry: return 70;
    case Mood::Excited: return 65;
    case Mood::Affectionate: return 60;
    case Mood::Happy: return 55;
    case Mood::Confused: return 50;
    case Mood::Curious: return 45;
    case Mood::Sad: return 40;
    case Mood::Sleepy: return 30;
    case Mood::Sleeping: return 30;
    case Mood::Neutral: return 10;
    default: return 10;
  }
}

enum class GestureEvent : uint8_t {
  None = 0,
  SingleTap,
  DoubleTap,
  LongPress,
  RepeatedTaps,
  Shake,
  TiltLeft,
  TiltRight,
  TiltForward,
  TiltBack,
  SuddenMovement,
  IdleSleepy,
  IdleSleep,
  WakeUp
};

inline const char* gestureName(GestureEvent e) {
  switch (e) {
    case GestureEvent::None: return "none";
    case GestureEvent::SingleTap: return "single_tap";
    case GestureEvent::DoubleTap: return "double_tap";
    case GestureEvent::LongPress: return "long_press";
    case GestureEvent::RepeatedTaps: return "repeated_taps";
    case GestureEvent::Shake: return "shake";
    case GestureEvent::TiltLeft: return "tilt_left";
    case GestureEvent::TiltRight: return "tilt_right";
    case GestureEvent::TiltForward: return "tilt_forward";
    case GestureEvent::TiltBack: return "tilt_back";
    case GestureEvent::SuddenMovement: return "sudden_movement";
    case GestureEvent::IdleSleepy: return "idle_sleepy";
    case GestureEvent::IdleSleep: return "idle_sleep";
    case GestureEvent::WakeUp: return "wake_up";
    default: return "unknown";
  }
}

struct SensorState {
  float ax = 0, ay = 0, az = 0; // g
  float gx = 0, gy = 0, gz = 0; // deg/s
  float pitch = 0;              // deg
  float roll = 0;               // deg
  bool mpuOk = false;
  bool touchRaw = false;
};

struct FaceState {
  Mood mood = Mood::Neutral;
  float eyeOffsetX = 0;   // -1..1 look direction
  float eyeOffsetY = 0;
  float eyeOpenness = 1.0f; // 0..1
  float mouthCurve = 0.0f;  // -1 sad .. 1 happy
  bool heartEyes = false;
  bool dizzy = false;
  bool sleeping = false;
  bool showZzz = false;
  uint8_t animPhase = 0;
};

struct DeviceSettings {
  char deviceName[32] = "Beymax";
  char timezonePosix[48] = "NPT-5:45";
  char timezoneName[48] = "Asia/Kathmandu";
  bool use24Hour = true;
  bool showClock = true;
  uint8_t brightness = 200;      // 0-255 (mapped to contrast)
  uint8_t animSpeed = 100;       // percent
  uint8_t sensorSensitivity = 100; // percent
  uint32_t idleSleepyMs = 45000;
  uint32_t idleSleepMs = 120000;
  // reaction enables
  bool enableTouch = true;
  bool enableShake = true;
  bool enableTilt = true;
  bool enableIdle = true;
};
