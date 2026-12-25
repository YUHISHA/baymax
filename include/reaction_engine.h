#pragma once

#include <Arduino.h>
#include "types.h"
#include "config.h"

class ReactionEngine {
 public:
  void begin();
  void handleGesture(GestureEvent g, uint32_t nowMs);
  void update(uint32_t nowMs);

  const FaceState& face() const { return _face; }
  Mood currentMood() const { return _currentMood; }
  GestureEvent lastEvent() const { return _lastEvent; }
  uint32_t lastEventMs() const { return _lastEventMs; }

  bool consumeShowDate(); // for double-tap UI

  void setSettings(const DeviceSettings& s);

 private:
  void applyMood(Mood mood, uint32_t durationMs, uint32_t nowMs, bool force = false);
  void setBaseMood(Mood mood);
  void updateFaceForMood(uint32_t nowMs);
  void decayToIdle(uint32_t nowMs);
  Mood moodForGesture(GestureEvent g);

  FaceState _face;
  Mood _currentMood = Mood::Neutral;
  Mood _baseMood = Mood::Neutral;
  uint32_t _moodUntilMs = 0;
  uint32_t _lastEventMs = 0;
  GestureEvent _lastEvent = GestureEvent::None;
  uint32_t _lastInteractionMs = 0;

  bool _showDateOverlay = false;
  uint32_t _showDateUntilMs = 0;

  // personality-ish state
  float _happiness = 60;
  float _energy = 70;
  float _curiosity = 50;
  float _sleepiness = 10;

  DeviceSettings _settings;
};
