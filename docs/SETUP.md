# Beymax - Setup, Testing & Troubleshooting

## Install
1. PlatformIO CLI or VS Code PlatformIO extension.
2. `pio run` then `pio run -t upload` (first flash over USB).
3. For hosted web dashboard: `cd web && npm install && npm run build`; copy `web/dist/*` to `data/`; `pio run -t uploadfs`.
4. Monitor: `pio device monitor -b 115200`.

## First Boot
- I2C scan prints found addresses (expect 0x3C OLED, 0x68 MPU6050).
- No saved Wi-Fi -> AP `Beymax-Setup` at `http://192.168.4.1/`, captive portal at `/wifi`.
- After STA connect, NTP syncs automatically for Asia/Kathmandu (`NPT-5:45`).
- Dashboard served at `http://<device-ip>/`, live updates via `ws://<device-ip>:81`.

## Testing Checklist
- Offline: tap (happy), double tap (date overlay), long press (affectionate / dismiss date), rapid taps (excited), shake (dizzy), tilts (eye direction), sudden movement (surprised), idle (sleepy -> sleeping).
- REST: `GET /api/status`, `POST /api/settings`, `POST /api/reaction`, `POST /api/time/sync`, `POST /api/device/restart`.
- WebSocket: connect to port 81, send `{"cmd":"ping"}`, observe `status` every 500ms and `expression`/`gesture` events.
- OTA: upload `.bin` via dashboard or `POST /api/ota`, confirm reboot and new version in `/api/ota`.

## Troubleshooting
- **OLED blank**: verify SDA=GPIO4/SCL=GPIO5; try toggling `DisplayConfig::USE_SH1106` in `include/config.h`; check I2C scan output.
- **MPU6050 missing**: check AD0->GND for 0x68; ensure 3V3 and common GND; observe `[SENSOR]` serial logs.
- **Touch always HIGH/LOW**: TTP223 modules vary; invert `digitalRead(Pins::TOUCH)` in `sensor_manager.cpp` if active-low.
- **AP portal not appearing**: clear `beymax_wifi` NVS namespace or wait for 3 failed STA attempts.
- **Time wrong**: ensure STA internet access; call `POST /api/time/sync`; POSIX TZ sign is inverted (UTC+5:45 = `NPT-5:45`).
- **OTA fails**: check available OTA partition size (~1.8MB), confirm valid ESP32-C3 `.bin`, upload over stable Wi-Fi/power; previous firmware is preserved on failure.

## Docs
- `docs/HARDWARE.md` — pin mapping & wiring
- `docs/API.md` — REST API
- `docs/WEBSOCKET_OTA.md` — WebSocket events, OTA & dashboard
