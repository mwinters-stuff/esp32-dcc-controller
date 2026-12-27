#!/usr/bin/env bash
set -euo pipefail

usage() {
  cat <<'EOF'
Usage: ./run.sh --transport uart|jtag --port PORT [--openocd-board CONFIG]

Build, flash, and monitor the PowerSettings Unity test app.

Options:
  --transport MODE       Flash over uart or jtag
  --port PORT            Serial port used for flashing (UART) and monitoring
  --openocd-board CONFIG OpenOCD board config for JTAG
                         (default: board/esp32p4-builtin.cfg)
  -h, --help             Show this help

The serial port may also be supplied through ESPPORT.
EOF
}

fail() {
  printf 'Error: %s\n' "$1" >&2
  exit 2
}

transport=""
port="${ESPPORT:-}"
openocd_board="${OPENOCD_BOARD:-board/esp32p4-builtin.cfg}"

while (($#)); do
  case "$1" in
  --transport | -t)
    (($# >= 2)) || fail "--transport requires uart or jtag"
    transport="$2"
    shift 2
    ;;
  --port | -p)
    (($# >= 2)) || fail "--port requires a device path"
    port="$2"
    shift 2
    ;;
  --openocd-board)
    (($# >= 2)) || fail "--openocd-board requires a config path"
    openocd_board="$2"
    shift 2
    ;;
  -h | --help)
    usage
    exit 0
    ;;
  *)
    usage >&2
    fail "unknown option: $1"
    ;;
  esac
done

[[ "$transport" == uart || "$transport" == jtag ]] || fail "choose --transport uart or jtag"
[[ -n "$port" ]] || fail "provide --port or set ESPPORT"
command -v idf.py >/dev/null 2>&1 || fail "activate ESP-IDF before running this script"

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$script_dir"

idf.py -B build-p4 -DIDF_TARGET=esp32p4 -DSDKCONFIG="$script_dir/sdkconfig.p4" build

if [[ "$transport" == uart ]]; then
  idf.py -B build-p4 -DIDF_TARGET=esp32p4 -DSDKCONFIG="$script_dir/sdkconfig.p4" -p "$port" flash monitor
else
  command -v openocd >/dev/null 2>&1 || fail "OpenOCD is not on PATH; activate ESP-IDF first"
  openocd -f "$openocd_board" -c "program_esp build-p4/bootloader/bootloader.bin 0x2000 verify; program_esp build-p4/partition_table/partition-table.bin 0x8000 verify; program_esp build-p4/power_settings_unity_tests.bin 0x10000 verify reset exit"
  idf.py -B build-p4 -DIDF_TARGET=esp32p4 -DSDKCONFIG="$script_dir/sdkconfig.p4" -p "$port" monitor
fi
