# Beymax Hardware & Wiring (Phase 1)

## Board
- ESP32-C3 Mini / ESP32-C3-DevKitM-1 (ESP32-C3, native USB)

## Pin Mapping (configured in `include/config.h`)

| Function | ESP32-C3 GPIO | Notes |
|---|---:|---|
| I2C SDA (OLED + MPU6050) | GPIO4 | Safe GPIO, no strapping role |
| I2C SCL (OLED + MPU6050) | GPIO5 | Safe GPIO, no strapping role |
| Touch sensor OUT | GPIO6 | Digital input, active HIGH (module DO) |
| 3V3 | 3V3 | Power for OLED/MPU6050/touch |
| GND | GND | Common ground |

### Pins avoided
- GPIO18/GPIO19: USB D-/D+ (native USB) — do not use.
- GPIO20/GPIO21: UART0 RX/TX — reserved for serial debug.
- GPIO0/1/2/3/8/9/10: boot/strapping/flash-related on some modules — avoided for reliability.
- GPIO12-17: SPI flash on most ESP32-C3 modules — do not use.

## Wiring

### 1.3" OLED (I2C, SH1106/SSD1306)
| OLED Pin | ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO4 |
| SCL | GPIO5 |

- Default I2C address: `0x3C` (some modules use `0x3D`).
- Driver: set `DisplayConfig::USE_SH1106` in `include/config.h` (`true` for SH1106, `false` for SSD1306).

### MPU6050 (I2C)
| MPU6050 Pin | ESP32-C3 |
|---|---|
| VCC | 3V3 (or VIN per module) |
| GND | GND |
| SDA | GPIO4 |
| SCL | GPIO5 |
| AD0 | GND (address 0x68) |
| INT | not connected (polled) |

- I2C address: `0x68` (AD0 low). If AD0 pulled high, address becomes `0x69` (update `config.h`).

### Capacitive Touch Sensor Module (TTP223 or similar)
| Touch Pin | ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| OUT/DO | GPIO6 |

- Assumes digital output: HIGH when touched, LOW when released.
- If your module is active-low, invert the read in `sensor_manager.cpp`.

## I2C Notes
- OLED and MPU6050 share the same I2C bus (SDA/SCL).
- Confirm both addresses do not conflict (`0x3C` OLED, `0x68` MPU6050).
- Firmware performs an I2C scan at boot and prints found addresses to Serial.

## Power Notes
- Power via USB-C on the ESP32-C3 dev board during development.
- Ensure common GND across all modules.
- Keep I2C wires short to reduce noise.
