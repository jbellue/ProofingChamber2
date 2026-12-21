# Code Review — ProofingChamber2

Review date: 2026-12-21
Scope: `firmware/src` (6.5k LOC C++), `firmware/tools`, `platformio.ini`, docs and repository metadata.
Hardware files were not reviewed.

No commit was made. All changes below are in the working tree only.

---

## 1. Verdict

The firmware is a well-structured hobby/embedded project: controllers are separated
from views, hardware is behind interfaces, and the web interface is read-only. The
main risks are not cosmetic; they are boot availability, input validation and
blocking calls that can leave the chamber unattended in a wrong state.

| Area | Assessment |
| --- | --- |
| Correctness and safety | Medium — several fixed bugs; validation and blocking boot remain |
| DRY / duplication | Medium — navigation and JSON state duplication removed; view/controller duplication remains |
| Architecture | Good layering, but `AppContext` is a global service locator |
| Tests / CI | Missing — interfaces exist but no test suite or CI job |
| Documentation | Was stale; now corrected for pins, default ranges and the read-only web interface |
| Reproducible build | Submodule is unregistered; platform and libraries are now pinned |

Recommended next step before shipping: fix the P0 items in §7.

---

## 2. Changes made in this review

### Correctness and safety

- Initialised controller/view state that was previously read uninitialised:
  `CoolingController` (`_endTime`, `_timeCalculator`, `_lastUpdateTime`, …),
  `AdjustTimeController` (`_title`, `_timeMode`, …), `AdjustValueController`
  (`_title`, `_path`, `_currentValue`, …), `DS18B20Manager::_lastUpdateTime`,
  `CoolingView::_timeWidth`.
- Added null/empty guards in `BaseController::initializeInputManager`, the
  controllers' `beginImpl`/`update`, `TemperatureController::loadTemperatureSettings`
  and the web state collector.
- Fixed the stack-buffer overflow in `AdjustValueView::drawValue` (a 6-byte buffer
  for a signed value plus the UTF-8 degree sign and terminator).
- Enlarged the temperature format buffers in `CoolingView`, `ProofingView` and
  `DataDisplayView` so `-127.0°C` is not truncated.
- Removed the client-message parsing from the WebSocket handler (the page is now
  receive-only), which also removes the out-of-bounds `data[len] = 0` write.
- Fixed `MenuActions::proofAtAction`: on `getLocalTime()` failure it used an
  uninitialised `tm` and prepared the screen twice. It now falls back to 00:00 and
  prepares once.
- Added the missing `break` in the `DS18B20Manager` error state.
- Removed the recursive `BaseController::begin()` variadic template (a call with
  arguments that had no matching `beginImpl` would recurse forever).
- `Graph` now guards unconfigured use and clamps normalised values; the invalid
  point sentinel and duplicate initialisation were consolidated in `clear()`.
- `Storage::getCharArray` rejects a zero-sized/null buffer and uses `<cstring>`.
- Web server `begin()` is now idempotent (it previously leaked a second WebSocket
  and registered duplicate routes if called twice).

### Behaviour changes worth checking on hardware

- **The web interface is now read-only.** All `/api/*` routes and their handlers
  were removed, and the page no longer has action buttons or a settings form. The
  page shows temperature, mode, active screen and timers; the server pushes state
  on connect and on change and ignores any client message. All control remains on
  the physical menu. The now-dead web operation entry points
  (`CoolingController::startCooling`/`stopCooling`, `ProofingController::stopProofing`)
  were removed.
- The page is a static string in `services/WebPage.h`, served with
  `AsyncWebServerRequest::send_P()`. It is no longer copied into a `String` for
  every request.
- The WebSocket state JSON is built directly into a reserved `String`; the
  `ArduinoJson` dependency (previously used only for that small payload) was
  removed from `platformio.ini`.
- `TemperatureController::setDefaultLimits()` was removed. It was ineffective:
  `setMode()` always reloaded limits from storage, which returns defaults while
  uninitialised. The per-mode defaults in `StorageConstants.h` are now used as the
  fallback (including when no storage pointer is set).
- Added `ITemperatureController::reloadSettings()`. The physical limit editor now
  calls it after saving, so a new limit applies immediately instead of waiting for
  the next mode change.
- `AdjustValueController` now reloads the temperature controller after a save.
- `DEBUG_PRINT`/`DEBUG_PRINTLN` are compiled out when `-DDEBUG=0`.

### DRY / cleanup

- `MenuActions`: nine near-identical navigation blocks replaced by `navigateTo()`
  and `prepareValueAdjust()`; the four limit actions now differ only in title/key.
- `WebServerService`: `broadcastScreenState()` and `sendStateToClient()` no longer
  duplicate state collection/serialisation; both use `collectState()` and
  `buildStateJson()`.
- `Menu`: the scroll-reset block duplicated in `beginImpl`, `handleMenuSelection`
  and `setCurrentMenu` is now `resetScrollToSelection()`.
- Removed dead or duplicate API: `DisplayManager::update()`, `drawStr()`,
  `getWidth()`; `AdjustTimeController::getTime()`; `MenuActions::saveTimezone()`;
  `IWebServerService::update()`; `InputManager::_lastButtonState`; an unused
  storage lookup in `DataDisplayController`; an unused `extern` in `MenuItems.cpp`.
- `MenuItems`: magic index `moreSettingsMenu[2]` named; `refreshTimezoneSelectionIcons`
  now fully initialises menus when called before boot initialisation.

### Documentation and repository hygiene

- Corrected the pin map and default heating range in `firmware/README.md`; the
  old values contradicted `main.cpp`.
- Added `firmware/WEB_INTERFACE.md` (the README linked to a file that did not exist).
- Corrected the root README's hardware layout and documented the generated-header /
  submodule requirement.
- Updated `.github/copilot-instructions.md` (architecture, pins, screen development,
  removed the non-existent `NullStorage`).
- Pinned all Arduino library versions in `platformio.ini` to the versions already
  present in `.pio/libdeps`.
- Removed the tracked symlink `firmware/_codeql_detected_source_root -> .` (a
  recursive directory loop) and added it to `.gitignore`.

---

## 3. Remaining findings — correctness and safety

### C1 (Low) — WebSocket state reads cross tasks

After making the web interface read-only, the AsyncTCP task no longer mutates
controllers, display or storage. The remaining cross-task access is the
`WS_EVT_CONNECT` handler → `sendStateToClient()` → `collectState()`, which reads
temperature, mode, screen name and timestamps while `loop()` may be updating them.
These are short, mostly scalar reads, but `screenName` is a `String` copy and the
pointers themselves are not atomic.

If strict consistency is wanted, have the WebSocket connect handler set a
"send state" flag and let `loop()` perform the snapshot and send; otherwise document
this as an accepted benign race. The high-severity mutation race that existed with
the `/api/*` endpoints is gone.

### C2 (High) — Boot can block forever, and blocks for at least 30 s

- `NetworkService::autoConnect()` sets `setConfigPortalTimeout(0)` (no timeout,
  portal stays open until configured). If no WiFi credentials exist and nobody
  configures the portal, the device never reaches the menu or the web server.
  The comment in `Initialization::drawScreen()` says it continues "after a short
  timeout", which is not what this setting does.
- After WiFi, `Initialization` starts the web server and then waits up to 30
  seconds for NTP inside `vTaskDelay(500)` loop. Because `loop()` is blocked, the
  display and encoder stay on the boot screen for up to 30 s (the web server is
  already running). A missing/timezone-blocked NTP server delays the UI.
- The `AutoConnect` AP callback toggles `WiFi.mode(WIFI_OFF)` and back to
  `WIFI_AP_STA` while the captive portal is starting; this is fragile.

Suggested fix: use a finite portal timeout (e.g. 180 s) and a non-blocking NTP
state machine; show the menu with a "time not synced" state if NTP fails, and
start the web server once WiFi is available. Do not cycle WiFi inside the AP
callback.

### C3 (High) — Temperature limits are not validated as a pair

- The physical limit editor (`AdjustValueController`) has no bounds or cross-field
  check; it can store any `int` for a limit that `TemperatureController` later reads
  into an `int8_t`.
- Choosing `lower >= upper` is accepted. With `lower >= upper`, the hysteresis
  logic either never turns the relay on or turns it on and off on consecutive
  readings.

Suggested fix: one `TemperatureSettings`/limits component that validates
`-50..100` and `lower < upper`, used by the physical menu. Reject the save (and
keep the previous value) rather than storing an invalid pair. This is also the
place to centralise the duplicated key/default pairs.

### C4 (Medium) — `getLocalTime()` return value is ignored

`CoolingController::update`, `ProofingController::update`,
`DataDisplayController::update` and `MenuActions::calculateProof*` call
`getLocalTime()` without checking the result. On a device whose clock has not been
synchronised, `struct tm` is left uninitialised before `mktime()`, which is
undefined behaviour and can produce a bogus timer. Guard with `if (!getLocalTime(...))`
and show/hold a "time not ready" state.

### C5 (Medium) — Screen transitions can call `begin()` twice

`ScreensManager::update()` calls `begin()` + `update(true)` on the next controller.
Several controllers also call `nextScreen->begin()` (or `menu->begin()`) before
returning `false`, and `startProofing()`/`startCooling()` call both
`setActiveScreen()` (which calls `begin()`) and then `begin()` again. This doubles
input resets, display setup and (for the temperature controller) mode configuration.

Suggested fix: make `ScreensManager` the only owner of `begin()` during a normal
transition. Controllers should only set `nextScreen` and return `false`. For
operation-driven transitions (`startProofing()`/`startCooling()`), add an explicit
`activate(controller)` helper that performs exactly one `begin()`.

### C6 (Low) — `WebServerService` instance lifetime

`WebServerService` is a global object; `begin()` allocates `AsyncWebServer` and
`AsyncWebSocket` with raw `new` and the destructor deletes them. It is never
destroyed in practice. A member object (or `std::unique_ptr`) would remove the
manual cleanup and the null checks.

### C7 (Low) — `NetworkService` raw `new WiFiManager`

Same pattern as C6. `WiFiManager` is allocated lazily to avoid including its
header in the .h; a `std::unique_ptr` with a forward-declared deleter, or a small
implementation-only pointer wrapper, would be safer.

---

## 4. DRY audit

Fixed in this pass: `MenuActions` navigation, web state JSON, menu scroll reset,
Graph initialisation, `BaseController` begin overloads.

Remaining duplication, ordered by value:

| # | Duplication | Where | Suggested extraction |
| --- | --- | --- | --- |
| D1 | Screen activation (`setActiveScreen`, `begin`, `delay`, `update(true)`, display refresh) is duplicated between `ScreensManager` and `ProofingController::startProofing` | `ScreensManager.cpp`, `ProofingController.cpp` | `ScreensManager::activate()` / `BaseController::activate()`; see C5 |
| D2 | Confirm/cancel toggle handling (`_onCancelButton`, encoder toggles, draw buttons, handle button) | `PowerOffController`, `RebootController`, `WiFiResetController`, `ConfirmTimezoneController` | `ConfirmController` base with `virtual void drawButtons(bool)`; or a helper in `BaseController` |
| D3 | `getLocalTime` + `mktime` in several places | `CoolingController`, `ProofingController`, `DataDisplayController`, `MenuActions::calculateProof*` | `utils/TimeUtils.h`: `bool nowLocal(tm&)`, `time_t nowEpoch()` |
| D4 | "Clear box, set color, draw formatted temperature" repeated | `CoolingView`, `ProofingView`, `DataDisplayView` | A `TemperatureTextView`/`drawTextCleared()` helper; also removes repeated ascent/descent math |
| D5 | NTP server strings duplicated | `Initialization.cpp`, `ConfirmTimezoneController.cpp` | Constants in `NetworkService` or a config header |
| D6 | `IBaseView` repeats five `IDisplayManager` forwarding methods | `IBaseView.h` | Hold `IDisplayManager*` and expose a `canvas()` accessor; or drop forwarding and let views use the interface directly |
| D7 | `DisplayManager::drawButtons` has separate single-button and multi-button layout code | `DisplayManager.cpp` | One layout loop with a single-button special case for centring |
| D8 | `Storage` + `StorageAdapter` forward seven methods to a static class | `Storage.*`, `services/StorageAdapter.*` | Make `Storage` an `IStorage` implementation (or a `PreferencesStorage` object) and delete the adapter/static layer |
| D9 | "Retour" back items are hand-written in every menu | `MenuItems.cpp` | `addBackItem(Menu::MenuItem*, Menu::MenuItem*)` helper |
| D10 | Dynamic timezone menus are built with raw `new[]` and special-case pointer setup | `MenuItems.cpp` | Static arrays sized from `TIMEZONE_COUNT`; one `buildMenu()` loop |
| D11 | Temperature formatting appears as `"%.1f°"` / `"%.1f°C"` in several views | Views | Shared `formatTemperature()` |
| D12 | `MenuActions` constructor takes ten controller pointers | `MenuActions.*` | Take `AppContext*` (or references) and resolve controllers from it |
| D13 | `InputManager` owns the DS18B20 sensor | `InputManager.*` | Separate `TemperatureSensor` service; input manager should only handle input |

---

## 5. Architecture and maintainability

- **Global service locator.** `appContext` is a mutable global struct of raw
  pointers, populated in `setup()`. It works, but every component can reach every
  other and tests must fake the world. Passing references at construction (or
  narrowing each interface) would make dependencies explicit.
- **`WebServerService` still mixes transport and state.** It is smaller now
  (read-only page + WebSocket), but it still serialises controller state and owns
  the server/socket lifecycle. A `WebState` snapshot type and a `WebServer`
  transport wrapper would separate those concerns. The HTML already lives in
  `WebPage.h`.
- **`Graph::draw(U8G2*, …)` leaks the display implementation** through
  `display->getDisplay()`. Add `drawPixel()`/`drawFrame()` to `IDisplayManager` and
  draw through the interface.
- **`MenuItems` constructs menus at boot using heap allocation and pointer
  identity** (`timezoneMenu[c].subMenu == currentMenu`). This is fragile if a menu
  is rebuilt. Store an explicit continent index in the menu item or in a parallel
  lookup table.
- **`I*` interfaces are currently unused by tests.** They are the right shape for
  testability, but there is no native test harness and `tools/test_timezones.cpp`
  is not part of the build.
- **`Menu` / `ScreensManager` ownership of lifecycle is split.** See C5. Decide who
  calls `begin()` and who calls `update(forceRedraw)`; today both sides do it.
- **`InputManager` naming.** It owns the temperature sensor and exposes
  `getTemperature()`, `slowTemperaturePolling()` through `IInputManager`. That mixes
  two hardware responsibilities.

---

## 6. Tests, CI and tooling

- Add a native PlatformIO environment and unit tests for pure logic:
  `SimpleTime`, `Graph` clamping/point ring, `TimezoneHelpers`, `Storage` key
  defaults (with a fake `IStorage`), and the web-state JSON builder (with a fake
  `AppContext`). These need no hardware.
- Add a GitHub Actions job that runs `pio run` (build only) and, preferably,
  `pio check` / `cppcheck`. There is currently no CI at all.
- Add a `.clang-format` file and format the tree once; style is inconsistent
  (brace placement, spacing, `#ifndef` vs `#pragma once`).
- `tools/test_timezones.cpp` should be a real test target or be removed. It also
  accesses `timezones::TIMEZONES` (static in the generated header), so a native
  test environment will need include paths.
- Run `cppcheck` after every change; it caught the uninitialised members fixed
  here. The remaining `cppcheck` output is clean after the fixes.

---

## 7. Prioritised action plan

### P0 — do before the next field test

1. Fix C2 (infinite portal timeout / blocking NTP boot).
2. Fix C3 (validate a pair of limits; clamp physical values).
3. Register the missing git submodule so a clean clone can build (see §9).

The platform pin (`espressif32@6.12.0`) has already been applied; verify it on a
clean machine as part of the next CI/build check.

### P1 — next maintenance window

5. C4 (`getLocalTime` failures), C5 (single owner of screen lifecycle).
6. D1/D2/D3/D4 extractions.
7. Add native tests and a CI build job.
8. Remove the remaining `getDisplay()` leak in `Graph` (see §5).
9. Decide whether the WebSocket read race (C1) needs the loop-task handoff.

### P2 — quality pass

10. D8 (`Storage`/`StorageAdapter`), D12 (`MenuActions` constructor), D13
    (split sensor from input manager).
11. Replace the global `AppContext` with explicit constructor injection where
    practical.
12. Add `.clang-format`, run it, and split `WebServerService` further (state
    snapshot vs transport).

---

## 8. Documentation / repository state

- `firmware/tools/posix_tz_db` is declared in `.gitmodules` but **is not registered
  in the index** (`git submodule status` is empty; the directory is an untracked
  nested repository). A clean clone will not have `zones.json`, and
  `pre_build.py` will fail before compilation because `Timezones.h` is git-ignored.
  Fix with `git submodule add` (or commit the gitlink and `.gitmodules`) and then
  verify a clean clone builds.
- `firmware/_codeql_detected_source_root` was a tracked symlink to `.` and has
  been removed; it is now ignored. Check whether CodeQL still needs it (it is a
  CodeQL convenience marker, not source).
- Hardware backups under `hardware/proofingChamber-backups/` are git-ignored and
  large; they are not part of the firmware and should stay out of the repository.
- `firmware/README.md`, `README.md`, `.github/copilot-instructions.md` and the new
  `firmware/WEB_INTERFACE.md` now agree with the code for pins, ranges, architecture
  and the read-only web interface. They will drift again unless the pin table and
  defaults are generated or reviewed with the code.
- `firmware/tools/README.md` says the generated header is git-ignored (true) and
  documents the submodule workflow (true once the submodule is registered).

---

## 9. Verification

- `cppcheck` (warning, performance, portability, inconclusive) over `firmware/src`
  after the fixes: no remaining warnings.
- Firmware build: the first verification attempt failed **before reaching project
  code** because the unpinned `platform = espressif32` resolved to the installed
  pioarduino platform 55.03.311 / Arduino core 3.3.11, while
  `AsyncTCP-esphome@2.1.4` includes `IPv6Address.h`, which that core does not
  provide. The platform is now pinned to the official `espressif32@6.12.0`
  (Arduino core 2.0.17); the follow-up build result is recorded below.
- No hardware was available. The following changes are especially worth a bench
  check: the read-only web page and WebSocket state updates, the 30 s NTP wait,
  the `AdjustValueView` display of negative values, the immediate limit reload after
  a physical save, and the DS18B20 recovery path.

> Build result: **SUCCESS** with the pinned platform (PlatformIO 6.2.0,
> espressif32 6.12.0, Arduino core 2.0.17). RAM: 46,212 bytes (14.1% of 327,680);
> flash: 1,071,360 bytes (81.7% of 1,310,720). The only warnings come from the
> third-party `OneWire.cpp` (`#undef` directives); project code compiled cleanly.

---

## 10. Review method and limits

- Read every file under `firmware/src` and `firmware/tools`, plus the project
  metadata and docs. Hardware schematics were not reviewed beyond checking that the
  pins named in the code exist on the ESP32-C3.
- Ran `cppcheck` and attempted a full PlatformIO build. No unit or hardware tests
  exist to run.
- Findings are based on static review; the concurrency issue in C1 and the timing
  issues in C2/C4 are the ones most in need of runtime validation.
