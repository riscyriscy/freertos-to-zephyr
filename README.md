# From FreeRTOS to Zephyr: companion code

This repository holds the programs, scripts and captured output behind the examples in From FreeRTOS to Zephyr by C. Paul Gordon (Embedded Think series). Each listing and each block of program output in the book comes from a file here, built against Zephyr 4.5.1 and FreeRTOS-Kernel V11.3.3.

## Layout

| Path | Contents |
|---|---|
| `west.yml` | The manifest. `west init -l` on this folder makes it the manifest repository of a workspace, and `west update` fetches Zephyr and the allow-listed modules. |
| `modules/ringbuf` | A small ring buffer module that the examples share, with its own Kconfig and CMake files |
| `examples/` | One directory per example: `sampler` (the application of chapter 10, with its variants, presets and tests), `freertos` (the FreeRTOS sampler and benchmark), `bench`, `bench_ext`, and the `ch03` to `ch19` directories named in the book |
| `captures/` | The commands and output of each run, as the book prints them |
| `tools/` | `env.sh` (build and run helpers), `capture.sh` (regenerates the captures of one chapter by name) and `count_programmed.py` (counts programmed bytes of a flash image file) and `shell_session.py` (drives the Zephyr shell of an emulated machine) |
| `run_all.sh` | Runs every capture section |

## What the examples need

Linux with Python 3 and a virtual environment that has `west` 1.5.0, CMake 3.28 or later, Ninja, `dtc`, `gperf`, an `arm-none-eabi-gcc` (13.2.1 was used, selected with `ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb` and `GNUARMEMB_TOOLCHAIN_PATH`), the host GCC for `native_sim`, and QEMU 8.2 (`qemu-system-arm`). The Zephyr SDK is the toolchain that the project documents, and it works in place of the Arm toolchain.

## Setting up the workspace

```
mkdir ws && cd ws
git clone https://github.com/riscyriscy/freertos-to-zephyr
west init -l freertos-to-zephyr
west update --narrow -o=--depth=1
west zephyr-export
west packages pip --install
cd freertos-to-zephyr
. tools/env.sh
```

On Ubuntu 24.04 the host tools are `git cmake ninja-build gperf device-tree-compiler python3-venv gcc-arm-none-eabi qemu-system-arm build-essential`.

The commands in the book and in `captures/` are typed in this folder, `freertos-to-zephyr`. `tools/env.sh` sets `ZEPHYR_BASE`, `ZEPHYR_TOOLCHAIN_VARIANT` and `GNUARMEMB_TOOLCHAIN_PATH` and loads the helper functions, and `tools/capture.sh ch04` regenerates `captures/ch04_sched.txt`. The sysbuild example of chapter 16 needs the `mbedtls`, `tf-psa-crypto` and `tf-psa-crypto-drivers` modules, which the manifest allows.

The multicore example of chapter 4 (`capture.sh ch04b`) builds for `qemu_cortex_a53/qemu_cortex_a53/smp` and needs `qemu-system-aarch64` and an AArch64 compiler. With the distribution compiler it is selected with `ZEPHYR_TOOLCHAIN_VARIANT=cross-compile` and `CROSS_COMPILE=/usr/bin/aarch64-linux-gnu-`, and the file `examples/ch04_smp/toolchain.conf` adds the two settings that compiler needs. Section names with a `b` suffix (`ch03b`, `ch04b`, `ch05b`, `ch06b`, `ch12b`, `ch14b`, `ch16b`, `ch18b`, `ch19b`) regenerate the captures that were added to the second version of the book; `ch16b` needs the sysbuild directory of `ch16` and `REUSE=1` reuses builds made earlier. The section `ch17c` regenerates the capture of the JSON example of chapter 17. The section `ch16c` runs and builds the self-confirming application of `examples/ch16_update`. The section `ch16d` builds the same application with MCUmgr for `mps2/an386`, runs it under QEMU and drives it from the host with `smpmgr` (`pip install smpmgr`, run with 0.20.3).

## Licence

MIT, see `LICENSE`. The examples include source from Zephyr and FreeRTOS only by reference through the manifest, and each of those projects keeps its own licence.
