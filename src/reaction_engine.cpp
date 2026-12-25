#include "reaction_engine.h"
#include <math.h>

void ReactionEngine::begin() {
  _currentMood = Mood::Neutral;
  _baseMood = Mood::Neutral;
  _face.mood = Mood::Neutral;
  _lastInteractionMs = millis();
  updateFaceForMood(millis());
}

void ReactionEngine::setSettings(const DeviceSettings& s) {
  _settings = s;
}

Mood ReactionEngine::moodForGesture(GestureEvent g) {
  switch (g) {
    case GestureEvent::SingleTap: return Mood::Happy;
    case GestureEvent::DoubleTap: return Mood::Curious;
    case GestureEvent::LongPress: return Mood::Affectionate;
    case GestureEvent::RepeatedTaps: return Mood::Excited;
    case GestureEvent::Shake: return Mood::Dizzy;
    case GestureEvent::TiltLeft:
    case GestureEvent::TiltRight: return Mood::Curious;
    case GestureEvent::TiltForward: return Mood::Confused;
    case GestureEvent::TiltBack: return Mood::Surprised;
    case GestureEvent::SuddenMovement: return Mood::Surprised;
    case GestureEvent::IdleSleepy: return Mood::Sleepy;
    case GestureEvent::IdleSleep: return Mood::Sleeping;
    case GestureEvent::WakeUp: return Mood::Neutral;
    default: return Mood::Neutral;
  }
}

void ReactionEngine::setBaseMood(Mood mood) {
  _baseMood = mood;
}

void ReactionEngine::applyMood(Mood mood, uint32_t durationMs, uint32_t nowMs, bool force) {
  uint8_t newP = moodPriority(mood);
  uint8_t curP = moodPriority(_currentMood);
  bool active = (nowMs < _moodUntilMs);

  // Priority rule: allow override if higher priority, or if not active, or forced.
  if (!force && active && newP < curP && _currentMood != mood) {
    return;
  }
  _currentMood = mood;
  _face.mood = mood;
  _moodUntilMs = nowMs + durationMs;
  updateFaceForMood(nowMs);
}

void ReactionEngine::handleGesture(GestureEvent g, uint32_t nowMs) {
  if (g == GestureEvent::None) return;
  _lastEvent = g;
  _lastEventMs = nowMs;

  // Any interaction resets idle timer (except idle transitions themselves)
  if (g != GestureEvent::IdleSleepy && g != GestureEvent::IdleSleep) {
    _lastInteractionMs = nowMs;
    _sleepiness = max(0.0f, _sleepiness - 15.0f);
    _energy = min(100.0f, _energy + 2.0f);
  }

  switch (g) {
    case GestureEvent::SingleTap:
      if (!_settings.enableTouch) return;
      _happiness = min(100.0f, _happiness + 6.0f);
      applyMood(Mood::Happy, 1800, nowMs);
      break;
    case GestureEvent::DoubleTap:
      if (!_settings.enableTouch) return;
      _curiosity = min(100.0f, _curiosity + 5.0f);
      _showDateOverlay = true;
      _showDateUntilMs = nowMs + 4000;
      applyMood(Mood::Curious, 1500, nowMs);
      break;
    case GestureEvent::LongPress:
      if (!_settings.enableTouch) return;
      _happiness = min(100.0f, _happiness + 10.0f);
      // Long press while date overlay is showing returns home (dismiss overlay)
      if (_showDateOverlay) {
        _showDateOverlay = false;
      }
      applyMood(Mood::Affectionate, 2500, nowMs);
      break;
    case GestureEvent::RepeatedTaps:
      if (!_settings.enableTouch) return;
      _energy = min(100.0f, _energy + 8.0f);
      _happiness = min(100.0f, _happiness + 4.0f);
      applyMood(Mood::Excited, 2200, nowMs);
      break;
    case GestureEvent::Shake:
      if (!_settings.enableShake) return;
      _energy = max(0.0f, _energy - 5.0f);
      _sleepiness = min(100.0f, _sleepiness + 5.0f);
      applyMood(Mood::Dizzy, 3000, nowMs, true); // high priority
      break;
    case GestureEvent::TiltLeft:
      if (!_settings.enableTilt) return;
      _face.eyeOffsetX = -1.0f; _face.eyeOffsetY = 0.0f;
      applyMood(Mood::Curious, 900, nowMs);
      break;
    case GestureEvent::TiltRight:
      if (!_settings.enableTilt) return;
      _face.eyeOffsetX = 1.0f; _face.eyeOffsetY = 0.0f;
      applyMood(Mood::Curious, 900, nowMs);
      break;
    case GestureEvent::TiltForward:
      if (!_settings.enableTilt) return;
      _face.eyeOffsetX = 0.0f; _face.eyeOffsetY = 0.6f;
      applyMood(Mood::Confused, 900, nowMs);
      break;
    case GestureEvent::TiltBack:
      if (!_settings.enableTilt) return;
      _face.eyeOffsetX = 0.0f; _face.eyeOffsetY = -0.6f;
      applyMood(Mood::Surprised, 900, nowMs);
      break;
    case GestureEvent::SuddenMovement:
      if (!_settings.enableShake) return;
      applyMood(Mood::Surprised, 1400, nowMs);
      break;
    case GestureEvent::IdleSleepy:
      if (!_settings.enableIdle) return;
      applyMood(Mood::Sleepy, 60000, nowMs);
      break;
    case GestureEvent::IdleSleep:
      if (!_settings.enableIdle) return;
      applyMood(Mood::Sleeping, 600000, nowMs);
      break;
    case GestureEvent::WakeUp:
      applyMood(Mood::Neutral, 800, nowMs, true);
      break;
    default:
      break;
  }
}

void ReactionEngine::update(uint32_t nowMs) {
  // Dismiss date overlay
  if (_showDateOverlay && nowMs > _showDateUntilMs) _showDateOverlay = false;

  // Idle progression
  uint32_t idle = nowMs - _lastInteractionMs;
  uint32_t sleepyMs = _settings.idleSleepyMs ? _settings.idleSleepyMs : AppConfig::IDLE_SLEEPY_MS;
  uint32_t sleepMs = _settings.idleSleepMs ? _settings.idleSleepMs : AppConfig::IDLE_SLEEP_MS;
  if (_settings.enableIdle) {
    if (idle > sleepMs && _currentMood != Mood::Sleeping && _currentMood != Mood::Dizzy) {
      handleGesture(GestureEvent::IdleSleep, nowMs);
    } else if (idle > sleepyMs && _currentMood != Mood::Sleepy && _currentMood != Mood::Sleeping && _currentMood != Mood::Dizzy) {
      handleGesture(GestureEvent::IdleSleepy, nowMs);
    }
  }

  // Gradual personality drift
  static uint32_t lastDrift = 0;
  if (nowMs - lastDrift > 5000) {
    lastDrift = nowMs;
    _sleepiness = min(100.0f, _sleepiness + 0.5f);
    if (_currentMood == Mood::Happy || _currentMood == Mood::Excited) _energy = max(0.0f, _energy - 0.3f);
  }

  decayToIdle(nowMs);
  updateFaceForMood(nowMs);
}

void ReactionEngine::decayToIdle(uint32_t nowMs) {
  if (nowMs < _moodUntilMs) return;
  // Return to a natural base mood
  Mood next = Mood::Neutral;
  if (_sleepiness > 80) next = Mood::Sleepy;
  else if (_happiness > 75 && _energy > 50) next = Mood::Happy;
  else if (_energy < 20) next = Mood::Sad;
  else next = Mood::Neutral;
  _currentMood = next;
  _face.mood = next;
}

void ReactionEngine::updateFaceForMood(uint32_t nowMs) {
  // Defaults
  _face.eyeOffsetX = 0;
  _face.eyeOffsetY = 0;
  _face.eyeOpenness = 1.0f;
  _face.mouthCurve = 0.0f;
  _face.heartEyes = false;
  _face.dizzy = false;
  _face.sleeping = false;
  _face.showZzz = false;

  // Gentle idle eye wander
  float t = nowMs / 1000.0f;
  float wanderX = sinf(t * 0.6f) * 0.25f;
  float wanderY = sinf(t * 0.4f + 0.5f) * 0.15f;

  switch (_currentMood) {
    case Mood::Neutral:
      _face.eyeOffsetX = wanderX; _face.eyeOffsetY = wanderY;
      _face.mouthCurve = 0.1f;
      break;
    case Mood::Happy:
      _face.eyeOffsetX = wanderX; _face.eyeOffsetY = -0.1f;
      _face.eyeOpenness = 0.7f; // happy squint
      _face.mouthCurve = 1.0f;
      break;
    case Mood::Sad:
      _face.eyeOffsetX = -0.2f; _face.eyeOffsetY = 0.2f;
      _face.eyeOpenness = 0.8f;
      _face.mouthCurve = -0.8f;
      break;
    case Mood::Angry:
      _face.eyeOffsetX = 0; _face.eyeOffsetY = 0;
      _face.eyeOpenness = 0.9f;
      _face.mouthCurve = -0.6f;
      break;
    case Mood::Surprised:
      _face.eyeOffsetX = 0; _face.eyeOffsetY = -0.1f;
      _face.eyeOpenness = 1.2f;
      _face.mouthCurve = 0.0f;
      break;
    case Mood::Confused:
      _face.eyeOffsetX = 0.3f; _face.eyeOffsetY = 0.1f;
      _face.eyeOpenness = 0.9f;
      _face.mouthCurve = -0.2f;
      break;
    case Mood::Sleepy:
      _face.eyeOffsetX = 0; _face.eyeOffsetY = 0.2f;
      _face.eyeOpenness = 0.35f;
      _face.mouthCurve = 0.0f;
      _face.showZzz = ((nowMs / 1500) % 2) == 0;
      break;
    case Mood::Excited:
      _face.eyeOffsetX = wanderX; _face.eyeOffsetY = -0.15f;
      _face.eyeOpenness = 1.1f;
      _face.mouthCurve = 1.0f;
      break;
    case Mood::Dizzy:
      _face.dizzy = true;
      _face.mouthCurve = -0.3f;
      break;
    case Mood::Curious:
      _face.eyeOffsetX = 0.6f * sinf(t * 1.5f);
      _face.eyeOffsetY = -0.1f;
      _face.eyeOpenness = 1.0f;
      _face.mouthCurve = 0.2f;
      break;
    case Mood::Affectionate:
      _face.heartEyes = true;
      _face.mouthCurve = 0.8f;
      break;
    case Mood::Sleeping:
      _face.eyeOpenness = 0.05f;
      _face.mouthCurve = 0.0f;
      _face.sleeping = true;
      _face.showZzz = true;
      break;
  }
}

bool ReactionEngine::consumeShowDate() {
  // keep overlay visible until timeout; also allow external read
  return _showDateOverlay;
}
