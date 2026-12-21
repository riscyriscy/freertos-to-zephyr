#!/usr/bin/env bash
# Runs the examples and writes captures/NAME.txt: the commands as the book shows them and the real output.
# Usage: tools/capture.sh [section ...]   (no argument: every section)
set -u
cd "$(dirname "${BASH_SOURCE[0]}")/.."
. tools/env.sh
[ -d "$WS/../venv" ] && . "$WS/../venv/bin/activate"
mkdir -p "$BUILD" captures
OUT=captures

# cmd TEXT: print "$ TEXT" the way the book shows a command
cmd() { echo "\$ $*"; }
# quiet: drop the compiler warning that GCC 13.2 raises in Zephyr 4.5.1 headers and the ninja progress lines
quiet() { grep -v -E "__rbit|bit_rev.h|^\s+[0-9]+ \||\^~|In file included|^\s+from |In function|^\[[0-9]+/[0-9]+\]"; }

sec_ch01() {
    {
        cmd west --version;                     west --version
        cmd cmake --version \| head -n 1;       cmake --version | head -n 1
        cmd arm-none-eabi-gcc --version \| head -n 1; arm-none-eabi-gcc --version | head -n 1
        cmd qemu-system-arm --version \| head -n 1;   qemu-system-arm --version | head -n 1
        cmd head -n 4 zephyr/VERSION;           head -n 4 "$WS/zephyr/VERSION"
        cmd cat zephyr/SDK_VERSION;             cat "$WS/zephyr/SDK_VERSION"
        cmd west list
        (cd "$WS" && west list | awk '{printf "%-16s %-28s %s\n", $1, $2, $3}')
    } > $OUT/ch01_versions.txt 2>&1
}

sec_ch02() {
    if [ "${REUSE:-0}" != 1 ]; then
        (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb west build -p always -b mps2/an386 zephyr/samples/hello_world -d "$BUILD/hello" > "$BUILD/hello.log" 2>&1
         ZEPHYR_TOOLCHAIN_VARIANT=host west build -p always -b native_sim/native/64 zephyr/samples/hello_world -d "$BUILD/hellosim" > "$BUILD/hellosim.log" 2>&1)
    fi
    {
        cmd west build -p always -b mps2/an386 zephyr/samples/hello_world
        grep -E "^(-- Board:|-- Found toolchain|Memory region|\s+(FLASH|RAM|IDT_LIST):)" "$BUILD/hello.log" | sed 's/^-- //'
        echo
        cmd west build -t run
        runq hello 4 5
    } > $OUT/ch02_hello.txt 2>&1
    {
        cmd west build -t rom_report
        (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb west build -d "$BUILD/hello" -t rom_report 2>&1 | awk '/^Path/{on=1} on' | grep -E "^(Path|Root|├── |└── )|^=+$" | sed 's/ *$//' | cut -c1-120 | awk '!(/^=+$/ && n++>0)')
    } > $OUT/ch02_rom.txt 2>&1
    {
        cmd west build -p always -b native_sim/native/64 zephyr/samples/hello_world
        grep -E "^(-- Board:|-- Found toolchain)" "$BUILD/hellosim.log" | sed 's/^-- //'
        cmd ./build/zephyr/zephyr.exe
        timeout 3 "$BUILD/hellosim/zephyr/zephyr.exe" 2>&1 | head -n 4
    } > $OUT/ch02_native_sim.txt 2>&1
    {
        cmd west boards -n \"nucleo_f429zi\|native_sim\|mps2\|qemu_cortex_m3\"
        (cd "$WS" && west boards -n 'nucleo_f429zi|native_sim$|mps2$|qemu_cortex_m3' 2>&1 | head -n 8)
        cmd west boards -n nucleo_f429zi --format \"{name}  {qualifiers}\"
        (cd "$WS" && west boards -n nucleo_f429zi --format '{name} {qualifiers}')
        cmd west boards -n mps2 --format \"{name} {qualifiers}\"
        (cd "$WS" && west boards -n '^mps2$' --format '{name} {qualifiers}')
    } > $OUT/ch02_boards.txt 2>&1
}

sec_ch03() {
    { cmd west build -b mps2/an386 examples/ch03_kernel
      cmd west build -d build -t run
      runq ch03 4 7; } > $OUT/ch03_kernel.txt 2>&1
}

sec_ch04() {
    { cmd west build -b mps2/an386 examples/ch04_sched
      cmd west build -d build -t run
      runq ch04 6 30; } > $OUT/ch04_sched.txt 2>&1
}

sec_ch05() {
    { cmd west build -b mps2/an386 examples/ch05_memory
      cmd west build -d build -t run
      runq ch05 4 30; } > $OUT/ch05_memory.txt 2>&1
    {
        for c in 1 2 3; do
            case $c in
              1) what="CASE 1: k_event_post without CONFIG_EVENTS";;
              2) what="CASE 2: k_sem_take(&s, 500) with a bare integer";;
              3) what="CASE 3: k_thread_stack_space_get without CONFIG_INIT_STACKS and CONFIG_THREAD_STACK_INFO";;
            esac
            echo "== $what"
            cmd west build -b mps2/an386 examples/ch05_errors -- -DCASE=$c
            grep -E "error:|undefined reference" "$BUILD/ch05e$c.log" | grep -v -E "^/usr/bin/arm|FAILED" | sed -e 's#/tmp/zb/zws/##' -e 's#/tmp/zb/b/ch05e[0-9]#build#' | cut -c1-200 | head -n 3
        done
    } > $OUT/ch05_errors.txt 2>&1
}

sec_ch07() {
    { cmd west build -b mps2/an386 examples/ch07_devicetree
      cmd west build -d build -t run
      runq ch07 3 12; } > $OUT/ch07_devicetree.txt 2>&1
    { cmd grep -n -A5 \"zephyr,user {\" build/zephyr/zephyr.dts
      grep -A5 "zephyr,user {" "$BUILD/ch07/zephyr/zephyr.dts" | sed 's#freertos-to-zephyr/##'
      cmd grep -n "current-speed" build/zephyr/zephyr.dts
      grep "current-speed" "$BUILD/ch07/zephyr/zephyr.dts" | sed 's#freertos-to-zephyr/##'; } > $OUT/ch07_zephyr_dts.txt 2>&1
    { echo "== An alias that does not exist"
      cmd west build -b mps2/an386 examples/ch07_devicetree -- -DCASE=1
      grep -E "error:" "$BUILD/ch07e1.log" | sed -e 's#/tmp/zb/zws/##' -e 's#/tmp/zb/b/ch07e1/##' | cut -c1-200 | head -n 2
      echo; echo "== A device whose node is disabled"
      cmd west build -b mps2/an386 examples/ch07_devicetree -- -DCASE=2 -DEXTRA_DTC_OVERLAY_FILE=cases/disable_uart1.overlay
      grep -E "error:" "$BUILD/ch07e2.log" | sed -e 's#/tmp/zb/zws/##' | cut -c1-200 | head -n 1
      echo; echo "== A property that the binding does not declare"
      cmd west build -b mps2/an386 examples/ch07_devicetree -- -DEXTRA_DTC_OVERLAY_FILE=cases/typo.overlay
      grep -E "devicetree error" "$BUILD/ch07e0.log" | sed -e 's#/tmp/zb/zws/##' -e 's#/tmp/zb/b/ch07e0/#build/#' | cut -c1-240
    } > $OUT/ch07_errors.txt 2>&1
}

sec_ch08() {
    { cmd west build -b mps2/an386 examples/ch08_driver
      cmd west build -d build -t run
      runq ch08 3 20; } > $OUT/ch08_driver.txt 2>&1
    { cmd west build -d build -t initlevels
      (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb west build -d "$BUILD/ch08" -t initlevels 2>&1 | quiet | grep -v -E "^-- west|^\[0/1\]") ; } > $OUT/ch08_initlevels.txt 2>&1
}

sec_ch14() {
    { cmd west build -b native_sim/native/64 examples/ch14_settings
      cmd rm -f flash.bin
      rm -f "$BUILD/flash.bin"
      for i in 1 2 3; do
          cmd ./build/zephyr/zephyr.exe --flash=flash.bin
          (cd "$BUILD" && timeout 3 ./ch14/zephyr/zephyr.exe --flash="$BUILD/flash.bin" 2>&1 | grep -v -E "^$|^Stopped")
      done; } > $OUT/ch14_settings.txt 2>&1
}

sec_ch15() {
    for c in 0 1 2 3; do
      { case $c in 0) w="a user thread inside its partition";; 1) w="a user thread that reads kernel data";; 2) w="a user thread that uses an object it was not granted";; 3) w="a user thread that writes kernel data";; esac
        echo "== $w"
        cmd west build -b mps2/an386 examples/ch15_userspace -- -DCASE=$c
        cmd west build -d build -t run
        runq ch15_$c 3 40 | grep -v -E "^s\[|^fpscr|^r[0-9]|^ xpsr|No EXC_RETURN"; echo; } >> $OUT/ch15_userspace.txt 2>&1
    done
}

sec_ch18() {
    {
        cmd west build -b mps2/an386 examples/bench
        cmd west build -d build -t run
        runq bench386 12 30
        echo
        cmd west build -b mps2/an386 examples/bench -- -DEXTRA_CONF_FILE=nofpu.conf
        runq bench386nf 12 30
        echo
        cmd west build -b mps2/an386 examples/bench -- -DEXTRA_CONF_FILE=ts.conf
        runq bench_ts 12 30
        echo
        cmd west build -b mps2/an386 examples/bench -- -DEXTRA_CONF_FILE=nots.conf
        runq bench386ts 12 30
        echo
        cmd qemu-system-arm -machine mps2-an386 -nographic -icount shift=5,sleep=off -semihosting-config enable=on,target=native -kernel bench.elf
        (cd "$BUILD" && timeout 20 $QEMU -semihosting-config enable=on,target=native -kernel frt/bench/bench.elf 2>&1 | grep -v "terminating on signal" | head -n 12)
    } > $OUT/ch18_cost.txt 2>&1
    {
        cmd arm-none-eabi-size bench.elf zephyr.elf
        (cd "$BUILD" && arm-none-eabi-size frt/bench/bench.elf bench386/zephyr/zephyr.elf bench386nf/zephyr/zephyr.elf bench_ts/zephyr/zephyr.elf bench386ts/zephyr/zephyr.elf | sed -e 's#frt/bench/##' -e 's#/zephyr/zephyr.elf##')
    } > $OUT/ch18_size.txt 2>&1
}

sec_ch11() {
    local T=freertos-to-zephyr/examples/sampler/tests/ringbuf
    filt() { grep -E "^(ERROR|INFO)" | grep -E "ERROR|test scenarios|executed test|Using '|handler.log" | sed -e "s#$BUILD#build#g" -e 's/Total complete.*//' | grep -v '^INFO    - $' | cut -c1-190; }
    { cmd west twister -T $T -p native_sim/native/64
      (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=host west twister -T $T -p native_sim/native/64 -O "$BUILD/tw3" --clobber-output 2>&1 | filt)
      echo
      cmd cat twister-out/.../app.ringbuf.broken/handler.log
      sed -n 1,14p "$BUILD/tw3/native_sim_native_64/host_gnu/$T/app.ringbuf.broken/handler.log"
    } > $OUT/ch11_twister_fail.txt 2>&1
    { cmd west twister -T $T -p native_sim/native/64 -s app.ringbuf
      (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=host west twister -T $T -p native_sim/native/64 -s app.ringbuf -O "$BUILD/tw4" --clobber-output 2>&1 | filt)
      echo
      cmd west twister -T $T -p qemu_cortex_m3 -s app.ringbuf --disable-warnings-as-errors
      (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb west twister -T $T -p qemu_cortex_m3 -s app.ringbuf --disable-warnings-as-errors -O "$BUILD/tw5" --clobber-output 2>&1 | filt)
    } > $OUT/ch11_twister.txt 2>&1
}

sec_ch16() {
    # sysbuild with MCUboot; an existing build in $BUILD/sysb is reused when REUSE=1
    if [ "${REUSE:-0}" != 1 ]; then
        (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb west build -p always --sysbuild -b nucleo_f429zi freertos-to-zephyr/examples/sampler -d "$BUILD/sysb" -- -DSB_CONFIG_BOOTLOADER_MCUBOOT=y -DSB_CONFIG_BOOT_SIGNATURE_TYPE_ECDSA_P256=y > "$BUILD/sysb.log" 2>&1)
    fi
    {
        cmd west build --sysbuild -b nucleo_f429zi examples/sampler -- -DSB_CONFIG_BOOTLOADER_MCUBOOT=y -DSB_CONFIG_BOOT_SIGNATURE_TYPE_ECDSA_P256=y
        grep -E "WARNING: Using default|Unable to determine erase size/total size of slot0|Unable to calculate minimum number" -A1 "$BUILD/sysb.log" | grep -v "^--" | sed 's/^ *//' | grep -v '^$' | head -n 8
        grep -E "^\s+(FLASH|RAM):" "$BUILD/sysb.log"
    } > $OUT/ch16_sysbuild.txt 2>&1
    {
        cmd ls -l build/sampler/zephyr/zephyr.bin build/sampler/zephyr/zephyr.signed.bin build/mcuboot/zephyr/zephyr.bin
        (cd "$BUILD/sysb" && ls -l sampler/zephyr/zephyr.bin sampler/zephyr/zephyr.signed.bin mcuboot/zephyr/zephyr.bin | awk '{print $5, $9}')
        echo
        cmd imgtool dumpinfo build/sampler/zephyr/zephyr.signed.bin
        python3 "$WS/bootloader/mcuboot/scripts/imgtool.py" dumpinfo "$BUILD/sysb/sampler/zephyr/zephyr.signed.bin" 2>&1 | sed -n 1,12p
        python3 "$WS/bootloader/mcuboot/scripts/imgtool.py" dumpinfo "$BUILD/sysb/sampler/zephyr/zephyr.signed.bin" 2>&1 | grep -E "type:|len:" | paste - - | head -n 4
        echo
        cmd "grep -A2 'label = \"image' build/sampler/zephyr/zephyr.dts"
        grep -E "label = \"(mcuboot|image-)" -A2 "$BUILD/sysb/sampler/zephyr/zephyr.dts" | grep -E "label|reg" | sed -E 's/ +\/\*.*//; s/^ +//' | sed -E 's/\t+/ /g' | paste -d' ' - - | head -n 4
    } > $OUT/ch16_images.txt 2>&1
}

# Chapters 9 and 10: the sampler in its build variants. REUSE=1 reads the logs of builds made earlier in $BUILD.
sec_ch10() {
    build() { # NAME BOARD [west args]
        local n=$1 b=$2; shift 2
        if [ "${REUSE:-0}" != 1 ]; then
            (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb west build -p always -b $b freertos-to-zephyr/examples/sampler -d "$BUILD/$n" "$@" > "$BUILD/$n.log" 2>&1)
        fi
    }
    sz() { grep -E "^\s+(FLASH|RAM):" "$BUILD/$1.log" | head -n 2 | awk '{printf "%s %s %s ", $1, $2, $3}'; echo; }
    build nuc_soft nucleo_f429zi
    build nuc_hard nucleo_f429zi -- -DEXTRA_CONF_FILE=hardfp.conf
    build nuc_plain_ok nucleo_f429zi -- -DEXTRA_CONF_FILE="hardfp.conf;plain.conf" -DAPP_PLAIN=ON
    build nuc_plain_bad nucleo_f429zi -- -DEXTRA_CONF_FILE="hardfp.conf;plain.conf" -DAPP_PLAIN_NOLINK=ON
    build samp_rel mps2/an386 -- -DFILE_SUFFIX=release
    build nuc_rtt nucleo_f429zi -- -S rtt-console
    {
        cmd west build -b nucleo_f429zi examples/sampler;                                        sz nuc_soft
        cmd west build -b nucleo_f429zi examples/sampler -- -DEXTRA_CONF_FILE=hardfp.conf;        sz nuc_hard
        cmd west build -b nucleo_f429zi examples/sampler -- -DEXTRA_CONF_FILE=hardfp.conf -DAPP_PLAIN=ON;  sz nuc_plain_ok
        cmd west build -b mps2/an386 examples/sampler -- -DFILE_SUFFIX=release;                   sz samp_rel
        cmd west build -b nucleo_f429zi examples/sampler -S rtt-console;                          sz nuc_rtt
    } > $OUT/ch10_variants.txt 2>&1
    {
        cmd west build -b nucleo_f429zi examples/sampler -- -DEXTRA_CONF_FILE=hardfp.conf -DAPP_PLAIN_NOLINK=ON
        grep -E "uses VFP register|failed to merge" "$BUILD/nuc_plain_bad.log" | sed -e 's#/usr/lib/gcc/arm-none-eabi/13.2.1/../../../arm-none-eabi/bin/##' -e 's#^ld.bfd: error:#error:#'
    } > $OUT/ch09_plain_target.txt 2>&1
    {
        cmd west build -b mps2/an386 examples/sampler
        cmd west build -d build -t run
        runq samp386 14 8
        echo
        cmd west build -b native_sim/native/64 examples/sampler
        cmd ./build/zephyr/zephyr.exe
        runsim sampsim 3 5
    } > $OUT/ch10_run.txt 2>&1
}

# Chapter 10: CMake presets (the build tree goes to ../../../build/NAME, outside the repository)
sec_ch10b() {
    cd examples/sampler
    {
        cmd cmake --list-presets
        cmake --list-presets 2>&1 | grep -v '^$'
        cmd cmake --preset qemu
        cmake --preset qemu 2>&1 | grep -E "^Preset|BOARD=|ZEPHYR_TOOLCHAIN_VARIANT|^-- (Application|Board|Build files)" | sed "s#$WS#WEST_TOPDIR#g"
        cmd cmake --build --preset qemu
        cmake --build --preset qemu 2>&1 | quiet | grep -E "FLASH|RAM|Linking C executable zephyr/zephyr.elf"
    } > ../../$OUT/ch10_presets.txt 2>&1
    cd ../..
}

sec_ch17() {
    {
        cmd cmake -S examples/freertos -B build-frt -G Ninja
        cmd ninja -C build-frt port_freertos
        cmd qemu-system-arm -machine mps2-an386 -nographic -icount shift=5,sleep=off -semihosting-config enable=on,target=native -kernel port_freertos.elf
        (cd "$BUILD" && timeout 30 $QEMU -semihosting-config enable=on,target=native -kernel frt/port/port_freertos.elf 2>&1 | grep -v "terminating on signal" | head -n 6)
        echo
        cmd west build -b mps2/an386 examples/ch17_port/zephyr
        cmd west build -d build -t run
        runq port_zephyr 14 6
    } > $OUT/ch17_port.txt 2>&1
    {
        cmd arm-none-eabi-size port_freertos.elf zephyr.elf
        (cd "$BUILD" && arm-none-eabi-size frt/port/port_freertos.elf port_zephyr/zephyr/zephyr.elf | sed -e 's#frt/port/##' -e 's#port_zephyr/zephyr/##')
        echo
        cmd arm-none-eabi-size sampler.elf zephyr.elf
        (cd "$BUILD" && arm-none-eabi-size frt/sampler/sampler.elf samp386/zephyr/zephyr.elf | sed -e 's#frt/sampler/##' -e 's#samp386/zephyr/##')
        echo
        cmd arm-none-eabi-size zephyr.elf
        (cd "$BUILD" && arm-none-eabi-size cmsis/zephyr/zephyr.elf | sed -e 's#cmsis/zephyr/##')
    } > $OUT/ch17_size.txt 2>&1
}

sec_ch19() {
    {
        cmd "grep -ril 'tms570\\|hercules' zephyr/ | wc -l"
        grep -ril 'tms570\|hercules' "$WS/zephyr" | wc -l
        cmd ls zephyr/boards/amd
        ls "$WS/zephyr/boards/amd"
        cmd ls zephyr/soc/amd
        ls "$WS/zephyr/soc/amd"
        cmd "west boards -n 'versal|zynqmp|kv260' --format '{name}'"
        (cd "$WS" && west boards -n 'versal|zynqmp|kv260' --format '{name}' | sort | head -n 12)
        cmd ls zephyr/boards/ti \| head
        ls "$WS/zephyr/boards/ti" | head -n 12
        cmd ls zephyr/boards/st \| wc -l
        ls "$WS/zephyr/boards/st" | wc -l
        cmd ls zephyr/boards \| wc -l
        ls "$WS/zephyr/boards" | wc -l
        cmd ls zephyr/arch/arm/core
        ls "$WS/zephyr/arch/arm/core"
        cmd ls zephyr/arch
        ls "$WS/zephyr/arch"
    } > $OUT/ch19_tree.txt 2>&1
}

sec_ch06() {
    local W="west build --cmake-only -p always"
    {
        cmd west build -b mps2/an386 examples/sampler
        grep -E "^(Parsing|Loaded configuration|Merged configuration)" "$BUILD/k2.log" | grep -v dep.conf | sed -e "s#$WS/##" -e "s#$BUILD/samp386#build#"
    } > $OUT/ch06_merge.txt 2>&1
    {
        cmd grep -E \"CONFIG_APP_\|CONFIG_RINGBUF\|CONFIG_THREAD_NAME\" build/zephyr/.config
        grep -E "CONFIG_APP_|CONFIG_RINGBUF|CONFIG_THREAD_NAME" "$BUILD/samp386/zephyr/.config"
        cmd grep -E \"CONFIG_APP_\|CONFIG_RINGBUF\" build/zephyr/include/generated/zephyr/autoconf.h
        grep -E "CONFIG_APP_|CONFIG_RINGBUF" "$BUILD/samp386/zephyr/include/generated/zephyr/autoconf.h"
    } > $OUT/ch06_config.txt 2>&1
    {
        cmd grep SYS_CLOCK_TICKS_PER_SEC build/zephyr/.config
        echo "mps2/an386:     $(grep SYS_CLOCK_TICKS_PER_SEC "$BUILD/samp386/zephyr/.config")"
        echo "nucleo_f429zi:  $(grep SYS_CLOCK_TICKS_PER_SEC "$BUILD/nuc_soft/zephyr/.config")"
        echo "native_sim:     $(grep SYS_CLOCK_TICKS_PER_SEC "$BUILD/sampsim/zephyr/.config")"
        echo "mps2/an386:     $(grep -E 'CONFIG_FPU[= ]|CONFIG_ARM_MPU[= ]' "$BUILD/samp386/zephyr/.config" | tr '\n' ' ')"
        echo "nucleo_f429zi:  $(grep -E 'CONFIG_FPU[= ]|CONFIG_ARM_MPU[= ]' "$BUILD/nuc_soft/zephyr/.config" | tr '\n' ' ')"
    } > $OUT/ch06_board_defaults.txt 2>&1
    {
        cmd echo CONFIG_SHELL_BACKEND_SERIAL=y \> dep.conf
        echo CONFIG_SHELL_BACKEND_SERIAL=y > "$BUILD/dep.conf"
        cmd west build -b mps2/an386 examples/sampler -- -DEXTRA_CONF_FILE=dep.conf
        (cd "$WS" && ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb west build --cmake-only -p always -b mps2/an386 freertos-to-zephyr/examples/sampler -d "$BUILD/k2" -- -DEXTRA_CONF_FILE="$BUILD/dep.conf" > "$BUILD/k2.log" 2>&1; echo "exit status $?" > "$BUILD/k2.rc")
        sed -n '/^warning: SHELL_BACKEND_SERIAL/,/^$/p' "$BUILD/k2.log" | head -n 4 | tr '\n' ' ' | sed -e 's/(defined at [^)]*) //' -e 's/ See .*//' | fold -s -w 110; echo
        cat "$BUILD/k2.rc"
        cmd grep SHELL_BACKEND_SERIAL build/zephyr/.config
        grep SHELL_BACKEND_SERIAL "$BUILD/k2/zephyr/.config" | head -n 2
    } > $OUT/ch06_unmet.txt 2>&1
}

sec_ch12() {
    {
        cmd west build -b mps2/an386 examples/sampler -- -DEXTRA_CONF_FILE=shell.conf
        cmd python3 tools/shell_session.py build/zephyr/zephyr.elf \"kernel version\" \"kernel uptime\" \"kernel thread list\" \"kernel thread stacks\"
        python3 tools/shell_session.py "$BUILD/samp_shell/zephyr/zephyr.elf" "kernel version" "kernel uptime" "kernel thread list" "kernel thread stacks" 2>&1
    } > $OUT/ch12_shell.txt 2>&1
    {
        cmd west build -b mps2/an386 examples/sampler -- -DEXTRA_CONF_FILE=obs.conf
        cmd west build -d build -t run
        runq samp_obs 12 60 | sed -e 's/\x1b\[[0-9;]*[A-Za-z]//g' | tr -cd '\11\12\15\40-\176' | sed 's/uart:~\$ //g' | grep -v "^$" | awk '/Thread analyze/{n++} n<=1' | head -n 24
    } > $OUT/ch12_analyzer.txt 2>&1
    {
        cmd west build -b mps2/an386 examples/ch12_overflow
        cmd west build -d build -t run
        runq ch12_mpu 4 40 | grep -v -E "^s\[|^fpscr|^r[0-9]|^ xpsr|No EXC_RETURN"
        echo
        cmd west build -b mps2/an386 examples/ch12_overflow -- -DEXTRA_CONF_FILE=sentinel.conf
        runq ch12_sent 4 40 | tr -cd '\11\12\15\40-\176' | grep -v -E "^s\[|^fpscr|^r[0-9]|^ xpsr|No EXC_RETURN"
    } > $OUT/ch12_overflow.txt 2>&1
}

sec_ch13() {
    { cmd west build -b mps2/an386 examples/ch13_zbus
      cmd west build -d build -t run
      runq ch13 8 40; } > $OUT/ch13_zbus.txt 2>&1
}

sec_ch17b() {
    # CMSIS-RTOS v2 on Zephyr: the configuration of the example, and the same program with an empty thread pool
    { cmd west build -b mps2/an386 examples/ch17_cmsis
      cmd west build -d build -t run
      (cd "$WS" && zbuild mps2/an386 freertos-to-zephyr/examples/ch17_cmsis cmsis > /dev/null)
      runq cmsis 8 12; } > $OUT/ch17_cmsis.txt 2>&1
    { cmd west build -b mps2/an386 examples/ch17_cmsis
      cmd west build -d build -t run
      (cd "$WS" && zbuild mps2/an386 freertos-to-zephyr/examples/ch17_cmsis cmsis_silent -- -DCONFIG_CMSIS_V2_THREAD_DYNAMIC_MAX_COUNT=0 > /dev/null)
      runq cmsis_silent 8 12; } > $OUT/ch17_cmsis_silent.txt 2>&1
}

for s in "${@:-all}"; do
  if [ "$s" = all ]; then for f in $(declare -F | awk '{print $3}' | grep '^sec_'); do $f; done; else sec_$s; fi
done
