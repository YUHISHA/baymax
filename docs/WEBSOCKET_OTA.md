# Beymax WebSocket & OTA Documentation (Phases 7 & 9)

## WebSocket
- URL: `ws://<device-ip>:81` (links2004/WebSocketsServer on port 81, accepts any path)
- Heartbeat enabled (15s ping / 3s pong timeout / 2 misses)

### Server -> Client messages
```json
{"type":"status","device":"Beymax","version":"0.1.0","mood":"happy","expression":"happy",
 "lastEvent":"single_tap","uptimeMs":12345,"wifi":{"connected":true,"apMode":false,"ssid":"...","ip":"...","rssi":-55},
 "time":{"synced":true,"time":"14:23","date":"Fri 2026-12-25","timezone":"Asia/Kathmandu"},
 "sensor":{"mpu":true,"touch":false,"ax":0.0,"ay":0.0,"az":1.0,"pitch":0.0,"roll":0.0},"clients":1}
```
- `{"type":"expression","expression":"dizzy","ts":...}` — emitted immediately on expression change
- `{"type":"event","kind":"gesture","data":"shake","ts":...}` — emitted on sensor gestures
- `{"type":"event","kind":"ota_start"|"ota_progress"|"ota_success"|"ota_error","data":"..."}` — OTA updates
- `{"type":"pong"}` / `{"type":"error","message":"..."}`

### Client -> Server commands
- `{"cmd":"ping"}` -> `pong`
- `{"cmd":"get_status"}` -> immediate status broadcast
- `{"cmd":"trigger","gesture":"shake"}` -> triggers reaction (same gesture names as REST)
- `{"cmd":"restart"}` -> restarts device

## OTA Firmware Updates
- Partition table (`partitions.csv`): two 0x1C0000 OTA app slots + 0x60000 LittleFS (dashboard assets).
- Rollback: `esp_ota_mark_app_valid_cancel_rollback()` on boot; failed updates leave previous image intact.
- `GET /api/ota` — installed version, running partition, last status/progress/error
- `POST /api/ota` — raw `.bin` body (`Content-Type: application/octet-stream`), size validated against update partition, streamed directly to `Update` (no full-body RAM buffering), auto-reboots on success.

### Steps
1. Build firmware: `pio run`
2. Copy built dashboard to device filesystem (once): `cd web && npm install && npm run build`, then copy `web/dist/*` into `data/`, then `pio run -t uploadfs`
3. Upload firmware: `pio run -t upload` (USB for first flash), afterwards use the dashboard OTA page or `POST /api/ota` with `.pio/build/esp32-c3-devkitm-1/firmware.bin`.
4. Keep power stable during update; device reboots into new image.

## React Dashboard (`web/`)
- Stack: React + Vite + TypeScript + Tailwind CSS.
- Dev: `cd web; VITE_DEVICE_URL=http://<device-ip> npm run dev` (Vite proxies `/api` and `/ws` to device; WebSocket proxy targets port 81).
- Pages: Dashboard, Reactions, Personality, Time & Date, Device, OTA Update.
- Built output in `web/dist/` is copied to `data/` for hosting on the ESP32 LittleFS (`pio run -t uploadfs`).
