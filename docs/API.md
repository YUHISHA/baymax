# Beymax API & Connectivity (Phase 5/6)

## Wi-Fi behavior
- On boot: loads saved Wi-Fi credentials from NVS (`beymax_wifi` namespace).
- If credentials exist: connects as STA, retries on disconnect.
- If no credentials or 3 failed connect attempts: starts AP portal.
- AP name: `Beymax-Setup` (open). Captive DNS redirects to setup page.
- Setup page: `http://<ap-ip>/wifi` (also served at `/` in AP mode).

## REST API (HTTP, port 80)
Base: `http://<device-ip>/`

- `GET /api/status` — device status (mood, wifi, time, sensor snapshot, uptime, version)
- `GET /api/settings` — current settings
- `POST /api/settings` — update settings (JSON body; partial updates supported)
- `POST /api/reaction` — trigger gesture `{ "gesture": "shake" }`
- `POST /api/time/sync` — trigger NTP sync
- `GET /api/reactions` — list reaction categories/enabled flags
- `POST /api/reactions` — enable/disable categories `{ "enableTouch": true, ... }`
- `POST /api/device/restart` — restart device

### Gesture values for `/api/reaction`
`single_tap`, `double_tap`, `long_press`, `repeated_taps`, `shake`, `tilt_left`, `tilt_right`, `tilt_forward`, `tilt_back`, `sudden_movement`, `idle_sleepy`, `idle_sleep`, `wake_up`

### Settings JSON (POST /api/settings)
```json
{
  "deviceName": "Beymax",
  "timezonePosix": "NPT-5:45",
  "timezoneName": "Asia/Kathmandu",
  "use24Hour": true,
  "showClock": true,
  "brightness": 200,
  "animSpeed": 100,
  "sensorSensitivity": 100,
  "idleSleepyMs": 45000,
  "idleSleepMs": 120000,
  "enableTouch": true,
  "enableShake": true,
  "enableTilt": true,
  "enableIdle": true
}
```

## Time (NTP)
- Auto-syncs after Wi-Fi connects (once per connection).
- Manual sync: `POST /api/time/sync`.
- Default TZ: `NPT-5:45` (Asia/Kathmandu, UTC+5:45). POSIX TZ sign is inverted.
- Time is read from ESP32 system clock (works offline after sync until reboot/power loss).

## Persistence (NVS)
- Namespace `beymax`: device/settings.
- Namespace `beymax_wifi`: `ssid`, `pass`.

## Notes / limits (current phase)
- WebSocket live stream not yet added (Phase 7).
- OTA not yet added (Phase 9).
- Web dashboard not yet added (Phase 8) — API is ready for it.
- Auth is not enabled (LAN-only assumed). Add auth before exposing beyond trusted LAN.
