# Web Interface

The firmware serves a read-only status page on port 80. It is started after WiFi
is connected (see `screens/Initialization.cpp`).

The web interface cannot change the chamber. All controls (start/stop proofing,
scheduling, temperature limits, WiFi reset, reboot) remain on the physical menu.

## Access

- `http://<device-ip>/`
- `http://proofi.local/` (mDNS; started by `NetworkService::autoConnect`)

The page is not authenticated. It is intended for a trusted local network only.

## What is displayed

- Current temperature
- Operation mode (`heating`, `cooling` or `off`)
- Active screen name
- Elapsed proofing time while proofing
- Remaining cooling time while a delayed proof is scheduled
- WebSocket connection state

## WebSocket

Endpoint: `ws://<device-ip>/ws`

The server sends the current state immediately on connect and then pushes a new
object whenever the state changes (checked every 500 ms). The page never sends a
message; it only listens.

```json
{
  "temperature": 24.6,
  "mode": "heating",
  "screenName": "Proofing",
  "proofingStartTime": 1767225600,
  "coolingEndTime": 1767229200
}
```

- `mode` is `heating`, `cooling` or `off`.
- `proofingStartTime` is present only while proofing is active.
- `coolingEndTime` is present only while delayed cooling is active.
- Timestamps are Unix seconds; the browser computes elapsed/remaining time.

## HTTP endpoints

Only one route is registered:

| Method | Path | Description |
| --- | --- | --- |
| GET | `/` | Read-only status page |

There are no `/api/*` endpoints and no mutating routes. The WebSocket carries
status updates only; any message sent by a client is ignored.

## Implementation notes and limitations

- The page is a static raw string in `services/WebPage.h` and is served with
  `AsyncWebServerRequest::send_P()`, so it is not copied into a `String` per
  request. It is still compiled into flash as one ~10 kB string.
- The WebSocket handler runs in the AsyncTCP task. It only reads the current state
  and sends it; it never calls controller, display or storage methods.
- State broadcasts are triggered from `loop()` (every 500 ms) or by controllers
  through `notifyStateChange()`.
- If the device clock has not been synchronised, the time display is based on
  whatever the controllers currently report; the firmware does not yet gate the
  timer logic on a successful NTP sync. See `CODE_REVIEW.md` (C6).
