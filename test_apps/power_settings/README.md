# PowerSettings Unity Tests

This is a standalone ESP-IDF Unity test app. It compiles the production
`PowerSettings.cpp` directly and runs its tests on an ESP32-P4.

Run from this directory with ESP-IDF 6.1.1 activated:

Flashing this app replaces the firmware currently on the board and installs
this test app's partition table. To restore the controller afterward, flash
the normal project again.

```bash
./run.sh --transport uart --port /dev/ttyACM0
./run.sh --transport jtag --port /dev/ttyACM0
```

The script uses `build-p4` and `sdkconfig.p4`, leaving any older build and
configuration untouched. It builds before flashing and monitoring. For JTAG, `--port` is the
serial port used by IDF Monitor; OpenOCD uses the built-in ESP32-P4 JTAG config
by default. Override it with `--openocd-board` for another adapter. The port
can also be supplied through `ESPPORT`.

All test cases run automatically after boot. The partition table reserves an
isolated NVS partition at `0x7E0000`, so the persistence test does not erase or
modify the controller's settings. This test configuration requires a 16 MB
flash device, matching the controller's current partition layout. If OpenOCD
fails while programming, use the UART option.