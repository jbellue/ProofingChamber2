# Web Interface

The firmware serves a status page on port 80. It is started after WiFi is
connected (see `screens/Initialization.cpp`).

Apart from uploading new firmware, the web interface cannot change the chamber.
All controls (start/stop proofing, scheduling, temperature limits, WiFi reset,
reboot) remain on the physical menu.

## Access

- `http://<device-ip>/`
- `http://proofi.local/` (mDNS; started by `NetworkService::autoConnect`)

The page is not authenticated. It is intended for a trusted local network only.

## What is displayed

- Current temperature
- Operation mode (`heating`, `cooling` or `off`)
- Elapsed proofing time while proofing
- Remaining cooling time while a delayed proof is scheduled
- WebSocket connection state
- Firmware upload form with transfer progress

## WebSocket

Endpoint: `ws://<device-ip>/ws`

The server sends the current state immediately on connect and then pushes a new
object whenever the state changes (checked every 500 ms). The page never sends a
message; it only listens.

```json
{
  "temperature": 24.6,
  "mode": "heating",
  "proofingStartTime": 1767225600,
  "coolingEndTime": 1767229200
}
```

- `mode` is `heating`, `cooling` or `off`.
- `proofingStartTime` is present only while proofing is active.
- `coolingEndTime` is present only while delayed cooling is active.
- Timestamps are Unix seconds; the browser computes elapsed/remaining time.

## HTTP endpoints

| Method | Path | Description |
| --- | --- | --- |
| GET | `/` | Status page and firmware upload form |
| POST | `/update` | Upload new firmware (multipart, file field `firmware`) |

There are no `/api/*` endpoints. The WebSocket carries status updates only; any
message sent by a client is ignored.

## Firmware update

Upload the PlatformIO output `firmware.bin` (the app image, not the merged
bootloader image). The update does not depend on the active screen or on
proofing state, and it does not stop the temperature controllers while the
transfer is running.

The handler writes the image to the alternate OTA partition with the Arduino
`Update` library. On success the device replies `OK` and reboots after about
1.5 seconds, so the new firmware is running when the page reconnects. If the
upload fails or the connection drops, the device replies with the `Update` error
and keeps booting the existing firmware.

The upload endpoint is not authenticated, like the status page. Anyone who can
reach the device on the local network can replace its firmware. The page is
intended for a trusted network; add authentication before exposing it to an
untrusted one.

## Implementation notes and limitations

- The page is a static raw string in `services/WebPage.h` and is served with
  `AsyncWebServerRequest::send_P()`, so it is not copied into a `String` per
  request. It is still compiled into flash as one ~11 kB string.
- The WebSocket handler runs in the AsyncTCP task. It only reads the current state
  and sends it; it never calls controller, display or storage methods.
- The OTA upload handler also runs in the AsyncTCP task. It only calls the
  `Update` library; the reboot is scheduled from `loop()` via
  `WebServerService::update()`.
- State broadcasts are triggered from `loop()` (every 500 ms) or by controllers
  through `notifyStateChange()`.
- If the device clock has not been synchronised, the time display is based on
  whatever the controllers currently report; the firmware does not yet gate the
  timer logic on a successful NTP sync. See `CODE_REVIEW.md` (C6).
