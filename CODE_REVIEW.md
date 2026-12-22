# Code Review — ProofingChamber2

Review date: 2026-12-21
Scope: `firmware/src`, `firmware/test`, `firmware/tools`, `platformio.ini`, docs and
repository metadata. Hardware files were not reviewed.

The review findings have been addressed in the working history:
`9421163` (review fixes and read-only web interface), `1d6004b` (timezone
submodule), `d63f2e5` (remaining findings), plus the documentation commit that
adds this report.

---

## 1. Verdict

| Area | Assessment |
| --- | --- |
| Correctness and safety | Addressed — all C1–C7 findings fixed |
| DRY / duplication | Addressed — all D1–D13 findings implemented |
| Architecture | Improved; `AppContext` remains the deliberate composition root |
| Tests / CI | Native Unity tests and a GitHub Actions build/test workflow |
| Documentation | Corrected and expanded |
| Reproducible build | Timezone submodule registered; platform and libraries pinned |
| Hardware validation | Still required on the physical chamber |

The chamber safety behavior now has explicit limit validation, a finite WiFi
portal timeout, a non-blocking NTP start-up and a single owner for screen
activation. The remaining caveats are documented in §5.

---

## 2. What changed

### Web interface

- The web UI is read-only: all `/api/*` handlers, action buttons, schedule form
  and settings form were removed.
- The page shows temperature, mode, active screen and proofing/cooling timers.
- The server pushes state on WebSocket connect and on change; it ignores client
  messages.
- `WebPage.h` holds the static page and it is served through `send_P()`.
- `WebState.h/.cpp` holds the state snapshot and JSON formatter, independent of
  the Arduino transport.
- The state send for a new WebSocket client is queued from the AsyncTCP task and
  performed by `loop()`, so the async task no longer reads controller state.
- The web operation entry points (`startCooling`, `stopCooling`, `stopProofing`,
  `startCoolingWithDelay`) were removed as dead code.

### Boot, time and lifecycle

- The WiFi captive portal has a 120-second timeout; the AP callback no longer
  cycles the radio off/on.
- NTP is configured and left to sync in the background instead of blocking boot
  for 30 seconds.
- `utils/TimeUtils.h` centralises `time(nullptr)`/`getLocalTime()`.
- `getLocalTime()` failures are handled in the proofing, cooling, data-display
  and proof-time calculations.
- `ScreensManager` is the only owner of `begin()` during transitions; controllers
  no longer call `begin()` on the next screen, and the old `startProofing()`
  self-activation path was removed.

### Validation

- `TemperatureLimits.h` defines the valid range (-50..100), the lower/upper pair
  rules and the limit targets for heating/cooling.
- The physical limit editor clamps to the valid range and keeps `lower < upper`.
- `TemperatureController` rejects invalid stored pairs and falls back to the
  compiled defaults.
- The editor reloads the controller immediately after a save.

### DRY and architecture

- `ConfirmController` removes the duplicated confirm/cancel handling.
- `IBaseView` no longer forwards display methods; views use `IDisplayManager`
  directly and share the `drawTemperatureValue()` helper.
- `Graph` draws through `IDisplayManager` instead of exposing `U8G2*`.
- `DisplayManager::drawButtons()` has one layout loop for single and multiple
  buttons.
- `services::PreferencesStorage` implements `IStorage`; the static `Storage`
  class and `StorageAdapter` were removed.
- `ITemperatureSensor` separates DS18B20 polling from `InputManager`.
- `MenuItems` uses static storage for timezone menus and a `makeBackItem()`
  helper; no heap allocation at boot.
- `MenuActions` takes `AppContext*` instead of ten controller pointers.
- `WebServerService` uses `std::unique_ptr` for the async server/socket;
  `NetworkService` uses `std::unique_ptr<WiFiManager>`.
- Menu actions, timing helpers, temperature drawing and confirm/cancel screens
  were deduplicated.

### Timezone data

- `firmware/tools/posix_tz_db` is registered as a real git submodule.
- The POSIX strings are generated upstream by `gen-tz.py` and consumed from
  `zones.json`; the build regenerates `src/Timezones.h` automatically.
- Because several zones share a POSIX rule set, the UI also stores `tz_name`
  (`Continent/City`) so the selected entry is unambiguous.

### Tests, tooling and repository hygiene

- Added a native test environment (`pio test -e native`) with six tests covering
  `SimpleTime`, temperature-limit clamping, web-state JSON formatting and
  generated timezone data.
- Added `.github/workflows/ci.yml` for the ESP32 build and the native tests.
- Removed the unused `tools/test_timezones.cpp` smoke test.
- Added `.clang-format`; newly added files were formatted with it.
- Removed the tracked `_codeql_detected_source_root` directory symlink and added
  it to `.gitignore`.
- Pinned `platform = espressif32@6.12.0` and all library versions.
- Updated the README pin map, ranges, architecture notes, storage keys, testing
  instructions and web-interface description.

---

## 3. Finding resolution

| ID | Finding | Resolution |
| --- | --- | --- |
| C1 | WebSocket state read cross-task | Connection queues a pending client id; `loop()` sends the snapshot |
| C2 | Infinite portal / blocking NTP / AP radio cycling | Finite 120 s portal, asynchronous NTP, AP callback simplified |
| C3 | Limit pair not validated | `TemperatureLimits` range/pair validation plus controller fallback |
| C4 | `getLocalTime()` failure ignored | `TimeUtils` helpers and guarded local-time use |
| C5 | Screen `begin()` called twice | `ScreensManager` sole owner; controller transitions only set the next screen |
| C6 | Raw `new` for async server/socket | `std::unique_ptr` ownership |
| C7 | Raw `new WiFiManager` | `std::unique_ptr<WiFiManager>` |
| D1 | Duplicate screen activation | Removed `startProofing()` activation and duplicate `begin()` calls |
| D2 | Confirm/cancel duplication | `ConfirmController` |
| D3 | Repeated time conversion | `utils/TimeUtils.h` |
| D4 | Repeated temperature drawing | `IBaseView::drawTemperatureValue()` |
| D5 | Duplicate NTP strings | `INetworkService` defaults |
| D6 | `IBaseView` display forwarding | Forwarders removed; views use `IDisplayManager` |
| D7 | Duplicate button layouts | Single `DisplayManager::drawButtons()` loop |
| D8 | Static storage + adapter | `services::PreferencesStorage` implements `IStorage` |
| D9 | Hand-written back items | `makeBackItem()` |
| D10 | Heap timezone menus | Static flat menu pool |
| D11 | Temperature format duplication | Shared formatter helper |
| D12 | `MenuActions` constructor coupling | Takes `AppContext*` |
| D13 | `InputManager` owned the sensor | `ITemperatureSensor` / `DS18B20Manager` split |

---

## 4. Verification

- ESP32 build: **SUCCESS** with PlatformIO 6.2.0, `espressif32@6.12.0` and
  Arduino core 2.0.17. RAM: 57,580 bytes (17.6% of 327,680); flash: 1,071,340
  bytes (81.7% of 1,310,720).
- Native tests: **6/6 passed** (`pio test -e native`).
- `cppcheck` (warning, performance, portability, inconclusive) over
  `firmware/src`: no project findings.
- Hardware: not tested in this review. The following deserve a physical check:
  - Web page/WebSocket display after a fresh boot and after WiFi reconnect.
  - WiFi captive portal timeout behavior and NTP synchronization.
  - Limit editing at the range boundaries and with lower/upper ordering.
  - Proofing start after a cooling timer, both via the menu and after cancel.
  - DS18B20 recovery after disconnect/reconnect.
  - Display layout on the real OLED (temperature alignment, button widths).

---

## 5. Known caveats / deliberate choices

- **Full-tree clang-format is not applied.** `.clang-format` is present and newly
  added C++ files are formatted; reformatting every historical file would create
  a very large whitespace-only commit immediately before hardware validation.
- **`AppContext` is still a global composition root.** Controllers, views and
  services receive it by pointer and `MenuActions` now resolves its controller
  set from it. Removing the global entirely would be a larger design change with
  little runtime benefit for this firmware.
- **Timezone continent lookup still matches menu pointers.** The menus are now
  static and built once, so the pointer mapping is stable; an explicit continent
  index would be cleaner if menus ever become dynamic again.
- **The WiFi portal still blocks boot while it is open**, but only for a finite
  120 seconds and only when credentials are missing or invalid.
- **Hardware behavior is unverified.** The build and host tests cannot validate
  relay polarity, sensor timing, encoder debounce or display artifacts.

---

## 6. Review method and limits

- Reviewed every file under `firmware/src` and `firmware/tools`, plus project
  metadata and docs. Hardware schematics were not reviewed beyond checking the
  GPIOs used by the firmware.
- Ran `cppcheck`, a full PlatformIO build, and the native test suite. No physical
  hardware was available.
- Findings remain in the history as individual commits for traceability.

---

## 7. Post-review hardware validation

- Encoder bring-up: the EC11E has four quadrature transitions per detent. A
  `TWO03` trial produced exactly two ticks per click, confirming the four-step
  count. Latching at the detent (`FOUR3`) was sensitive to contact bounce at the
  rest position; a 2 ms edge gate rejected real transitions as well. The current
  firmware uses `FOUR0`, which latches at the mid-travel state, still one step
  per click but away from the bounce-prone detent. No time gate is applied.
- The remaining hardware checklist is unchanged: web status/reconnect, portal
  timeout, NTP sync, limit boundaries, cooling-to-proofing transition, DS18B20
  recovery, OLED layout, and relay polarity.
