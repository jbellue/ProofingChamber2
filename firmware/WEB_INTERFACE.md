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
- A discreet `Logs` link to the recent device logs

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

Log stream endpoint: `ws://<device-ip>/logs-ws`

Connect with `?since=<sequence>` to receive only log records newer than that
sequence. Each record is sent as `<sequence>\t<line>\n`. The server tracks a
cursor per client and never resends the whole tail. The viewer loads the
initial tail from `/logs.txt`, then keeps appending records from this socket;
clients never send a message.

## HTTP endpoints

| Method | Path | Description |
| --- | --- | --- |
| GET | `/` | Status page and firmware upload form |
| GET | `/logs` | Scrollable log viewer |
| GET | `/logs.txt` | Recent log tail as plain text |
| GET | `/proofi.svg` | Optimized Proofi mascot, used by the status page and favicon |
| POST | `/update` | Upload new firmware (multipart, file field `firmware`) |

There are no `/api/*` endpoints. The status WebSocket carries status updates
and the log socket carries log updates; any message sent by a client is ignored.

## Logs

The `Logs` link in the page footer opens a viewer with the last 32 log lines in
a scrollable monospace box. It keeps following the bottom unless you scroll up
and appends each new line as it is added; the existing box contents are never
replaced. If the socket drops, the page reconnects using the last sequence it
saw and catches up on anything missed. The raw text is available at
`/logs.txt`, which also returns an `X-Log-Sequence` header for the newest line
included. The lines include the ESP-IDF prefix (level, uptime, tag) and capture
the application's `Proofi` INFO logs plus any other ESP-IDF messages that pass
the current log-level filter.

The prebuilt Arduino core caps native ESP-IDF logging at `ERROR`, so the
application's `<DebugUtils.h>` logger writes its INFO lines directly to both
the log history and USB serial when a host is connected. ESP-IDF error messages
still reach the history through the `vprintf` hook.

The history lives only in RAM, starts when the firmware calls
`logging::begin()` at the start of `setup()`, and is cleared by a reboot. Each
line is capped at 128 characters, and the oldest line is overwritten once the
32-line ring is full. Logs emitted before the hook is installed are not
available.

The endpoint is read-only and has the same trusted-network exposure as the
rest of the web interface.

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

- Both pages are raw strings in `services/WebPage.h` and are served with
  `beginResponse_P()`, so they are not copied into a `String` per request.
- The logo is served from `src/ProofiLogo.h`, an optimized SVG copy of the
  repository-root `proofi.svg`. The same vector artwork is rasterized to a
  128x64 XBM in `BootLogo.h` for the OLED boot splash.
- The log history is a fixed 32 * 129-byte line buffer plus 32 sequence numbers
  in `utils/LogHistory.cpp`, and one fixed record buffer for WebSocket sends.
  Reads and writes are serialized with a spinlock and the `/logs.txt` handler
  takes an atomic snapshot and sequence number before building the response.
- The WebSocket handler runs in the AsyncTCP task. It only reads the current state
  and sends it; it never calls controller, display or storage methods.
- The OTA upload handler also runs in the AsyncTCP task. It only calls the
  `Update` library; the reboot is scheduled from `loop()` via
  `WebServerService::update()`.
- State broadcasts are triggered from `loop()` (every 500 ms) or by controllers
  through `notifyStateChange()`.
- Log sends are triggered from `loop()` by a change in the log ring's sequence
  number. Each connected log viewer keeps its own cursor, so only its unseen
  records are sent and no polling is needed.
- If the device clock has not been synchronised, the time display is based on
  whatever the controllers currently report; the firmware does not yet gate the
  timer logic on a successful NTP sync. See `CODE_REVIEW.md` (C6).
