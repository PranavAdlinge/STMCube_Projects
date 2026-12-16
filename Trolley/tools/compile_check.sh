#!/usr/bin/env bash
# Compile-check the Trolley projects without STM32CubeIDE, with the same
# compiler flags, defines, include paths and linker script as the .cproject
# (Debug configuration). Builds the program of both boards.
#
#   Trolley/tools/compile_check.sh                    # both boards
#   Trolley/tools/compile_check.sh Trolley_Receiver   # one board
#
# Needs arm-none-eabi-gcc (e.g. apt install gcc-arm-none-eabi libnewlib-arm-none-eabi).
# Output goes to a temporary folder; nothing is written inside the projects.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/trolley_build"
CC=arm-none-eabi-gcc
CPU="-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb"
DEFS="-DDEBUG -DUSE_HAL_DRIVER -DSTM32F401xC"
CFLAGS="$CPU -std=gnu11 -g3 -O0 -ffunction-sections -fdata-sections --specs=nano.specs"
WARN_APP="-Wall -Wextra -Werror -Wno-unused-parameter"
WARN_HAL="-Wall"

build() {
  local proj="$1"
  local P="$ROOT/$proj" O="$OUT/$proj"
  rm -rf "$O"; mkdir -p "$O"
  local INC="-I$P/Core/Inc -I$ROOT/Common/Inc -I$P/Drivers/STM32F4xx_HAL_Driver/Inc \
-I$P/Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I$P/Drivers/CMSIS/Device/ST/STM32F4xx/Include \
-I$P/Drivers/CMSIS/Include"
  local objs=()
  for f in "$P"/Core/Src/*.c "$ROOT"/Common/Src/*.c; do
    o="$O/app_$(basename "$f" .c).o"
    $CC $CFLAGS $DEFS $INC $WARN_APP -c "$f" -o "$o"
    objs+=("$o")
  done
  for f in "$P"/Drivers/STM32F4xx_HAL_Driver/Src/*.c; do
    o="$O/hal_$(basename "$f" .c).o"
    $CC $CFLAGS $DEFS $INC $WARN_HAL -c "$f" -o "$o"
    objs+=("$o")
  done
  $CC $CPU -g3 -x assembler-with-cpp -c "$P/Core/Startup/startup_stm32f401ccux.s" -o "$O/startup.o"
  objs+=("$O/startup.o")
  $CC $CPU -T"$P/STM32F401CCUX_FLASH.ld" --specs=nosys.specs --specs=nano.specs \
      -Wl,-Map="$O/$proj.map" -Wl,--gc-sections -static \
      -Wl,--start-group -lc -lm -Wl,--end-group "${objs[@]}" -o "$O/$proj.elf"
  printf '%-20s : ' "$proj"
  arm-none-eabi-size "$O/$proj.elf" | tail -1 | awk '{printf "OK  flash %6d B  ram %6d B\n", $1+$2, $2+$3}'
}

if [ $# -eq 1 ]; then
  build "$1"
else
  build Trolley_Transmitter
  build Trolley_Receiver
fi
