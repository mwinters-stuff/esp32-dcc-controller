# ESP32 DCC Controller

[![Build and test](https://github.com/mwinters-stuff/esp32-dcc-controller/actions/workflows/build.yml/badge.svg)](https://github.com/mwinters-stuff/esp32-dcc-controller/actions/workflows/build.yml)

Touchscreen DCC-EX throttle controller for ESP32-P4 using ESP-IDF and LVGL.
The top status bar shows the connected DCC server and Wi-Fi signal strength, refreshed every two seconds.
Wi-Fi percentage is an approximate linear scale from -100 dBm (0%) to -50 dBm (100%).

## Guition JC4880P443C_I_W, ESP32-P4 revision 3

The P4 build supports the 480x800 MIPI-DSI display, GT911 capacitive touch and
ESP32-C6 hosted Wi-Fi. Touch calibration is not needed. The hosted component is
pinned to the 2.12 series used by the board's existing C6 firmware; changing
the C6 firmware may require changing that dependency.

With ESP-IDF 6.1.1 activated:

```bash
idf.py build
idf.py -p <PORT> flash monitor
```

Check the connected serial port first (for example, `ls /dev/ttyACM* /dev/ttyUSB*`).
Flashing replaces the P4 firmware and partition table; it does not flash the C6.
Exit the monitor with `Ctrl+]`. Only the ESP32-P4 target is supported; an
ESP32-S3 build is rejected.

Rotary encoders are disabled by default. Choose unused pins before enabling
them: GPIO 5 and 7 are used by the display/touch, and GPIO 14-19 are used by
hosted Wi-Fi.

When the display sleeps, its backlight turns off and Wi-Fi/DCC disconnect after
the configured timeout. The P4 remains awake because the MIPI-DSI panel
continues scanning its framebuffer from PSRAM; light sleep is not used.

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
- `main/display/BottomButtons.*`
	- Creates up to three bottom-aligned buttons in left, middle, and right slots. Each slot can specify its label,
	  style, click handler, and width; empty slots are omitted. Handlers can capture their context. Returned button
	  pointers can be used to update labels or state.
- `main/display/ScreenListView.cpp`
	- Sizes screen lists between their title and bottom controls using the available content width.

### Shared Messages And Storage Keys

- `main/definitions.h`
	- LVGL message IDs (`MSG_WIFI_*`, `MSG_DCC_*`).
	- NVS namespaces/keys for Wi-Fi credentials and saved DCC host/port.

## Hardware Connections

The P4 display and GT911 touch configuration is in `main/display/P4Display.cpp`.
Rotary options are configured via `main/Kconfig.projbuild` and `idf.py menuconfig`;
select unused GPIOs before enabling the encoders.

On the roster screen, swipe left or right (or turn the navigation encoder) to switch locomotives.
Swipe vertically within a locomotive to reach its function buttons. The throttle encoder controls the visible locomotive.
Clicking the second (throttle) encoder brakes a moving locomotive by setting its speed to zero;
when stopped, clicking switches its direction.

## Host-side tests

The host tests compile production power-settings, TCP stream, DCC delegate,
message-bus, and bottom-button code with NVS, networking, protocol, FreeRTOS, and LVGL fakes.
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

The separate roster UI test uses the managed LVGL component and simulated touch
input with fake locomotive, network, and encoder dependencies; it does not
exercise the throttle encoder's event queue. First run an
ESP-IDF firmware build to fetch managed components, then run:

```bash
cmake -S tests/roster_ui -B build/roster-ui-tests
cmake --build build/roster-ui-tests --parallel
ctest --test-dir build/roster-ui-tests --output-on-failure
```

This does not replace testing on the device.
For on-device Unity tests, see `test_apps/power_settings/README.md`.
GitHub Actions runs the host tests, builds the Unity test app and controller
firmware using ESP-IDF 6.1.1, then runs the roster UI test. It does not run
tests on a device.

## Useful Files

- `sdkconfig` - active build configuration.
- `partitions.csv` - partition layout.
- `main/idf_component.yml` - external dependencies (LVGL, DCCEXProtocol, hosted Wi-Fi, mdns, button).


# Screenshot

Screenshots can be taken by going to the ip address with port number 8080. There you can take a screen shot
of the current screen and download it. The screenshots are saved as `screenshot_latest.ppm`.

[screenshot_latest.ppm](docs/screenshot_latest.ppm)

# delete nvs for testing

```
source /home/mathew/.espressif/tools/activate_idf_v6.1.0.sh
esptool.py -p /dev/ttyACM0 erase_region 0x7D6000 0x8000
```