#pragma once

#include <Arduino.h>

// -----------------------------------------------------------------------------
// Board: ESP32-C3 Mini / ESP32-C3-DevKitM-1
// -----------------------------------------------------------------------------
// Pin mapping notes (ESP32-C3):
// - GPIO18/GPIO19 are USB D-/D+ on native USB boards: DO NOT USE.
// - GPIO0, GPIO1, GPIO2, GPIO3, GPIO8, GPIO9, GPIO10 have boot/strapping roles.
//   They can be used with care, but avoid external pull-ups/downs that force
//   wrong boot states at reset.
// - GPIO20/GPIO21 are default UART0 RX/TX; avoid if using serial debug.
// - Safe general-purpose choices used here: GPIO4, GPIO5, GPIO6, GPIO7.
// -----------------------------------------------------------------------------

namespace Pins {
constexpr uint8_t I2C_SDA = 4;   // OLED + MPU6050 SDA
constexpr uint8_t I2C_SCL = 5;   // OLED + MPU6050 SCL
constexpr uint8_t TOUCH = 6;     // Capacitive touch module digital OUT
}

// I2C addresses (7-bit)
namespace I2CAddr {
constexpr uint8_t OLED = 0x3C;      // Common for 1.3" SH1106/SSD1306 modules
constexpr uint8_t MPU6050 = 0x68;   // AD0 low (default)
}

namespace DisplayConfig {
// Set to 1 for SH1106 128x64, 0 for SSD1306 128x64.
// 1.3" modules are commonly SH1106; change if your module uses SSD1306.
constexpr bool USE_SH1106 = true;
constexpr uint8_t WIDTH = 128;
constexpr uint8_t HEIGHT = 64;
}

namespace AppConfig {
constexpr const char* DEVICE_NAME = "Beymax";
constexpr const char* FW_VERSION = "0.1.0";
constexpr const char* DEFAULT_TZ = "NPT-5:45"; // Asia/Kathmandu (UTC+5:45), POSIX TZ
constexpr const char* TZ_NAME = "Asia/Kathmandu";
constexpr bool DEFAULT_24H = true;

// Timing
constexpr uint32_t SENSOR_SAMPLE_MS = 25;
constexpr uint32_t DISPLAY_FPS_MS = 33;      // ~30 FPS
constexpr uint32_t TOUCH_DEBOUNCE_MS = 35;
constexpr uint32_t LONG_TOUCH_MS = 900;
constexpr uint32_t DOUBLE_TOUCH_WINDOW_MS = 380;
constexpr uint32_t REACTION_TICK_MS = 20;
constexpr uint32_t IDLE_SLEEPY_MS = 45000;   // 45s to sleepy
constexpr uint32_t IDLE_SLEEP_MS = 120000;   // 2min to sleeping

// Sensor thresholds (tuned conservatively; adjustable via settings later)
constexpr float SHAKE_G_DELTA = 1.6f;        // g-units delta spike
constexpr uint16_t SHAKE_WINDOW_MS = 500;
constexpr uint8_t SHAKE_COUNT_TRIGGER = 3;
constexpr float TILT_ANGLE_DEG = 25.0f;
constexpr float SUDDEN_DELTA = 2.2f;
constexpr uint32_t GESTURE_COOLDOWN_MS = 1200;
}
