# ESP32-S3 DCC Controller

[![Build and test](https://github.com/mwinters-stuff/esp32-dcc-controller/actions/workflows/build.yml/badge.svg)](https://github.com/mwinters-stuff/esp32-dcc-controller/actions/workflows/build.yml)

Touchscreen DCC-EX Throttle controller running on ESP32-S3 with LVGL UI.

## Where Connections And Devices Are In Source

Use this map to find where network connections, discovered devices, and hardware devices are implemented.

### Entry Point

- `main/main.cpp`
	- App startup (`app_main`), NVS init, LVGL init, touch input callback, display sleep/wake logic.
	- Starts Wi-Fi init task and shows initial screens.

### Wi-Fi Connection And mDNS Device Discovery

- `main/utilities/WifiHandler.h`
	- Defines `WithrottleDevice` and Wi-Fi manager APIs.
- `main/utilities/WifiHandler.cpp`
	- Connects to saved/manual SSID.
	- Handles Wi-Fi events (`WIFI_EVENT`, `IP_EVENT`).
	- mDNS search loop for `_withrottle._tcp` devices.
	- Stores discovered devices in `withrottle_devices`.

### DCC Server TCP Connection And Protocol

- `main/connection/wifi_control.h`
	- `WifiControl` singleton that owns DCC TCP connection state.
- `main/connection/wifi_control.cpp`
	- Creates lwIP TCP connection to DCC server.
	- Owns `DCCEXProtocol` lifecycle and polling loop task.
	- Handles disconnect/failure and publishes LVGL messages.
- `main/connection/wifi_connection.h`
	- `TCPSocketStream` implementation over lwIP TCP.
	- Heartbeat timeout checks and error callback handling.
- `main/connection/dcc_delegate.h`
	- Delegate callbacks for roster, turnout, route, turntable, power, and loco updates.
- `main/connection/dcc_delegate.cpp`
	- Converts incoming DCC-EX protocol events into app/UI updates.

### UI Screens For Wi-Fi And DCC Devices

- `main/display/WifiConnectScreen.*`
	- Manual Wi-Fi connect UI.
- `main/display/WifiListScreen.*`
	- Shows discovered Wi-Fi / mDNS DCC devices.
- `main/display/ConnectDCC.*`
	- DCC connection screen and flow.
- `main/display/RosterList.*`
	- Locomotive roster list UI.
- `main/display/TurnoutList.*`
	- Turnout list and state changes.
- `main/display/RouteList.*`
	- Route controls.
- `main/display/TurntableList.*`
	- Turntable controls.

### Shared Messages And Storage Keys

- `main/definitions.h`
	- LVGL message IDs (`MSG_WIFI_*`, `MSG_DCC_*`).
	- NVS namespaces/keys for calibration, Wi-Fi credentials, and saved DCC host/port.

## Hardware Connections (Current Project Defaults)

Display and touch pins are defined in `main/LGFX_ILI9488_S3.hpp`:

| Device | Signal | ESP32-S3 GPIO |
|---|---|---|
| ILI9488 LCD | SCLK | 12 |
| ILI9488 LCD | MOSI | 11 |
| ILI9488 LCD / XPT2046 touch | MISO | 13 |
| ILI9488 LCD | DC | 8 |
| ILI9488 LCD | CS | 10 |
| ILI9488 LCD | RST | 16 |
| LCD backlight (PWM) | BL | 4 |
| XPT2046 touch | CS | 9 |

Rotary encoder is enabled in this project `sdkconfig` and currently set to:

- A: GPIO 5
- B: GPIO 6
- SW: GPIO 7

Rotary defaults/options are configured via `main/Kconfig.projbuild` and `idf.py menuconfig`.

On the roster screen, clicking the second (throttle) encoder brakes a moving locomotive by setting its speed to zero;
when stopped, clicking switches its direction.

## Wiring Diagram

![Static wiring diagram](docs/wiring-diagram.png)

Diagram source: `docs/wiring-diagram.dot` (regenerate with `dot -Tpng docs/wiring-diagram.dot -o docs/wiring-diagram.png`).

```mermaid
flowchart LR
	ESP[ESP32-S3]
	LCD[ILI9488 LCD]
	TOUCH[XPT2046 Touch]
	ENC[Rotary Encoder]

	ESP -->|GPIO12 SCLK| LCD
	ESP -->|GPIO11 MOSI| LCD
	ESP -->|GPIO13 MISO| LCD
	ESP -->|GPIO8 DC| LCD
	ESP -->|GPIO10 CS| LCD
	ESP -->|GPIO16 RST| LCD
	ESP -->|GPIO4 BL PWM| LCD

	ESP -->|GPIO12 SCLK| TOUCH
	ESP -->|GPIO11 MOSI| TOUCH
	ESP -->|GPIO13 MISO| TOUCH
	ESP -->|GPIO9 T_CS| TOUCH

	ESP -->|GPIO5 A| ENC
	ESP -->|GPIO6 B| ENC
	ESP -->|GPIO7 SW| ENC
```

Pin source files:

- `main/LGFX_ILI9488_S3.hpp` (LCD + touch)
- `sdkconfig` (current rotary encoder GPIO values)

## Hardware Photos

### Front View

![Front view of assembled controller](docs/dcc-front.png)

This photo shows the assembled setup with:

- 3.5 inch SPI TFT display module
- ESP32-S3 development board
- Rotary encoder module with `CLK`, `DT`, `SW`, `+`, and `-` pins

### Back View

![Back view of TFT module](docs/dcc-back.png)

The rear silkscreen on the display board confirms these interface labels:

- Touch: `T_IRQ`, `T_DO`, `T_DIN`, `T_CS`, `T_CLK`
- TFT / SPI: `SDO(MISO)`, `LED`, `SCK`, `SDI(MOSI)`, `DC/RS`, `RESET`, `CS`, `GND`, `VCC`
- SD card header: `SD_SCK`, `SD_MISO`, `SD_MOSI`, `SD_CS`

These photos are useful as the as-built hardware reference, while the pin table above remains the software pin mapping taken from the current source tree.

## How To Program (Flash) The ESP32-S3

This project uses ESP-IDF and targets `esp32s3`.

### Prerequisites

- ESP-IDF v6.1.0 or better installed.
- USB connected ESP32-S3 board.
- Serial permissions (Linux user in `dialout` group, if required).

### CLI Method (idf.py)

From project root:

```bash
cd /home/mathew/src/esp32-dcc-controller
source /home/mathew/.esp/v6.1.0/esp-idf/export.sh
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

Notes:

- Replace `/dev/ttyUSB0` with your board port (for example `/dev/ttyACM0`).
- Exit monitor with `Ctrl+]`.

### VS Code ESP-IDF Extension Method

1. Open this folder in VS Code.
2. Select the ESP-IDF target: `esp32s3`.
3. Run `ESP-IDF: Build your project`.
4. Run `ESP-IDF: Flash your project`.
5. Run `ESP-IDF: Monitor your device`.

## Host-side tests

The host tests compile production power-settings, TCP stream, DCC delegate,
and message-bus code with NVS, networking, protocol, FreeRTOS, and LVGL fakes.
They use GoogleTest and GoogleMock and need CMake and a C++17 compiler, but no
ESP-IDF installation or device.
CMake downloads a pinned GoogleTest release the first time it configures the
host tests, so an internet connection is needed initially:

```bash
cmake -S tests/host -B build/host-tests
cmake --build build/host-tests
ctest --test-dir build/host-tests --output-on-failure
```

The configure step also generates the compilation database used by clangd in
VS Code. Reconfigure after changing the host-test dependencies or build setup.
The ESP-IDF Unity test app uses its own build's compilation database.

The fakes do not validate actual NVS, lwIP, DCCEXProtocol, FreeRTOS, LVGL, or
hardware behavior.
For on-device Unity tests, see `test_apps/power_settings/README.md`.
GitHub Actions runs the host tests, then builds the Unity test app and the
controller firmware using ESP-IDF 6.1.1. It does not run tests on a device.

## Turntable Note

If you are using a DCC turntable, you currently need these upstream pull requests until they are merged, if that happens:

- `DCC-EX/EX-Turntable` PR 111: `https://github.com/DCC-EX/EX-Turntable/pull/111`
- `DCC-EX/CommandStation-EX` PR 517: `https://github.com/DCC-EX/CommandStation-EX/pull/517`

If you don't use those PR's then doing a 180 degree rotation
will not work.

## Useful Files

- `sdkconfig` - active build configuration.
- `partitions.csv` - partition layout.
- `main/idf_component.yml` - external dependencies (LVGL, LovyanGFX, DCCEXProtocol, mdns, button).


# Screenshot

Screenshots can be taken by going to the ip address with port number 8080. There you can take a screen shot
of the current screen and download it. The screenshots are saved as `screenshot_latest.ppm`.

[screenshot_latest.ppm](docs/screenshot_latest.ppm)

# delete nvs for testing

```
source /home/mathew/.espressif/tools/activate_idf_v6.1.0.sh
esptool.py -p /dev/ttyACM0 erase_region 0x7D6000 0x8000
```