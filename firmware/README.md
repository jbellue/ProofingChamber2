# Proofing Chamber

A smart temperature-controlled proofing chamber controller, built with ESP32-C3 and a 128x64 OLED display, with both physical controls and a web interface.

## Interfaces

### Physical Interface
- **Display**: SH1106 128x64 OLED (I2C interface)
- **Input**: Rotary encoder with push-button switch for menu navigation
- **LEDs**: Visual indicators for heating (GPIO 10) and cooling (GPIO 21) modes

### Web Interface
- **Access**: Browser-based status page accessible on local network
- **Features**: Live temperature, mode and timer display
- **Logs**: A discreet footer link to a live, scrollable log viewer
- **Firmware update**: Upload a `firmware.bin` from the browser
- **Documentation**: See [WEB_INTERFACE.md](WEB_INTERFACE.md)

The web page observes the device, but chamber controls remain on the physical
interface. The only web-side action is a firmware update.

## Hardware

### Components

- **Microcontroller**: ESP32-C3-DevKitM-1
- **Display**: SH1106 128x64 OLED (I2C interface)
- **Temperature Sensor**: DS18B20 (1-Wire protocol)
- **Rotary Encoder**: With push-button switch for menu navigation
- **Relays**: 
  - Heating relay (GPIO 1)
  - Cooling relay (GPIO 2)
- **LEDs**:
  - Proofing LED (GPIO 10) - indicates heating mode
  - Cooling LED (GPIO 21) - indicates cooling mode

### Wiring Diagram

Pins below match the definitions at the top of `src/main.cpp`.

```
ESP32-C3
├── GPIO 20 → DS18B20 (1-Wire)
├── GPIO 1  → Heating Relay
├── GPIO 2  → Cooling Relay
├── GPIO 6  → Rotary Encoder CLK
├── GPIO 7  → Rotary Encoder DT
├── GPIO 5  → Rotary Encoder SW
├── GPIO 10 → Proofing LED (cathode to GND)
├── GPIO 21 → Cooling LED (cathode to GND)
├── SDA (GPIO 8)  → SH1106 OLED SDA
├── SCL (GPIO 9)  → SH1106 OLED SCL
└── GND → All grounds connected

Power:
├── 5V → OLED VCC, Relay logic power
├── 3.3V → ESP32 power
└── GND → All grounds
```

## Features

### Temperature Control

- **Heating Mode**: Maintains target temperature using hysteresis control
  - Turns heater ON below lower limit
  - Turns heater OFF above upper limit
- **Cooling Mode**: Maintains target temperature with active cooling
  - Turns cooler ON above upper limit
  - Turns cooler OFF below lower limit

### Menu System

Navigate with rotary encoder, select with push button:

1. **Mettre en pousse** (Start Proofing) - Immediate heating mode
2. **Mettre en froid** (Cooling)
   - Pousser à... (Proof at specific time)
   - Pousser dans... (Proof in X time)
3. **Réglages** (Settings)
   - **Chaud** (Heating Settings)
     - Lower temperature limit
     - Upper temperature limit
   - **Froid** (Cooling Settings)
     - Lower temperature limit
     - Upper temperature limit
   - **Avancés** (Advanced Settings)
     - Données (Display current temperature)
     - Reset du WiFi (Reset WiFi & reboot)
     - Fuseau horaire (Timezone)
     - Redémarrer (Reboot)

If the menu is left idle for 5 minutes, the chamber outputs are turned off
and the device enters deep sleep. Press the encoder button to wake it; the
device then restarts and returns to the menu. Turning the encoder cannot wake
the ESP32-C3 from deep sleep because its CLK/DT lines are on GPIO6/7, which are
not RTC-capable wake pins.

### Data Storage

Settings are persisted to ESP32 NVS (Non-Volatile Storage) using the Preferences library:

```
Preference Keys:
  - h_lower
  - h_upper
  - c_lower
  - c_upper
  - timezone
  - tz_name
```

Default values:
- **Heating**: Range 23-32°C
- **Cooling**: Range 2-7°C

### Network Features

- WiFi Manager for easy WiFi configuration
- NTP time synchronization (configurable timezone)
- WiFi reset option available in advanced settings
- **Web Interface**: Status page on port 80
  - Real-time temperature, mode and timer display
  - Does not change chamber controls
  - Browser-based firmware update (`POST /update`)
  - See [WEB_INTERFACE.md](WEB_INTERFACE.md) for details

## Installation & Setup

### Prerequisites

- PlatformIO IDE or VS Code with PlatformIO extension
- Python 3.6+


### First Boot

1. Device will attempt to connect to WiFi via WiFi Manager
2. If no WiFi found, connect to the ESP32's AP and configure WiFi
3. Device will sync time from NTP server
4. Main menu will appear on display

## Usage Guide

### Starting a Proof

1. From main menu, select **Mettre en pousse**
   - Immediately activates heating mode
   - Displays elapsed time and current temperature
   - Shows temperature graph
   - Press button to cancel and return to menu

### Cooling with Delayed Start

1. From main menu, select **Mettre en froid** → **Pousser dans...**
2. Use encoder to set hours and minutes for delay
3. Press button to confirm each field
4. Device will cool until specified time, then switch to heating
5. Proofing screen appears when time reached

### Scheduled Proof

1. From main menu, select **Mettre en froid** → **Pousser à...**
2. Set the time when proofing should start (current time shown by default)
3. Device will cool until that time, then switch to heating

### Adjusting Temperature Limits

1. Navigate to **Réglages** → **Chaud** or **Froid**
2. Select the limit you want to adjust
3. Use encoder to increase/decrease value
4. Press button to confirm and save

### Temperature Graph

- Displays on proofing and cooling screens
- X-axis: Time (most recent on right)
- Y-axis: Temperature scale (configured per mode)
- Updates every 10 seconds

## Development

### Architecture

The project uses a layered architecture:

```
UI Layer (Views)
    ↓
Controllers (Screen Logic)
    ↓
Services (Temperature, Storage, Network, Reboot)
    ↓
Hardware Drivers (InputManager, DisplayManager, DS18B20Manager)
    ↓
Hardware (ESP32 Peripherals)
```

### Key Classes

- `Menu` - Main menu navigation
- `ProofingController` - Heating mode logic
- `CoolingController` - Cooling mode logic
- `TemperatureController` - Relay control & hysteresis
- `services::PreferencesStorage` - Persistent settings (`IStorage` implementation)
- `NetworkService` - WiFi & NTP
- `DS18B20Manager` - Temperature sensor polling (`ITemperatureSensor`)

### Testing

- `pio run -e esp32` builds the firmware
- `pio test -e native` runs the host-side unit tests in `test/test_review`
- CI runs both on every push and pull request
- Hardware behavior is verified manually on the device; keep the serial monitor
  open with `pio device monitor` when testing relays, the encoder and the OLED.

The PlatformIO platform is pinned to `espressif32@6.12.0` (Arduino core 2.0.17).
The timezone header is generated from the `posix_tz_db` submodule at build time.
