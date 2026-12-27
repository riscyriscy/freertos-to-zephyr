# Source this file: . tools/env.sh
# The workspace is the parent of this repository (west init -l freertos-to-zephyr; west update).
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WS="$(dirname "$REPO")"
export ZEPHYR_BASE="$WS/zephyr"
export ZEPHYR_TOOLCHAIN_VARIANT="${ZEPHYR_TOOLCHAIN_VARIANT:-gnuarmemb}"   # native_sim uses the host GCC regardless
export GNUARMEMB_TOOLCHAIN_PATH="${GNUARMEMB_TOOLCHAIN_PATH:-/usr}"
BUILD="${BUILD:-/tmp/zbuild}"          # build directories
QEMU="qemu-system-arm -machine mps2-an386 -nographic -icount shift=5,sleep=off"

# zbuild BOARD APP DIR [west build options after --]: Arm GNU toolchain for boards, host GCC for native_sim
zbuild() {
    local board="$1" app="$2" dir="$BUILD/$3"; shift 3
    if [[ "$board" == native_sim* ]]; then export ZEPHYR_TOOLCHAIN_VARIANT=host; else export ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb; fi
    west build -p always -b "$board" "$app" -d "$dir" "$@" > "$dir.log" 2>&1 || { tail -30 "$dir.log"; return 1; }
    grep -E "^\s+(FLASH|RAM):" "$dir.log" || true
}
# runq DIR SECONDS: run a Zephyr ELF on the QEMU machine for SECONDS of wall time
runq() { timeout "${2:-5}" $QEMU -kernel "$BUILD/$1/zephyr/zephyr.elf" > "$BUILD/$1.out" 2>&1; grep -v "terminating on signal" "$BUILD/$1.out" | head -n "${3:-60}"; true; }
# runsim DIR SECONDS: run a native_sim executable
runsim() { timeout "${2:-3}" "$BUILD/$1/zephyr/zephyr.exe" > "$BUILD/$1.out" 2>&1; head -n "${3:-60}" "$BUILD/$1.out"; true; }
