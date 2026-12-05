# LED_Blink — STM32F401CCU6 Black Pill

Starter project: blinks an LED once per second (default: the on-board LED on PC13).
It is a complete STM32CubeIDE project — HAL and CMSIS drivers are included,
so there is nothing to generate or download after cloning.

| Item          | Value                                                     | Where it is set |
|---------------|-----------------------------------------------------------|-----------------|
| Board         | STM32F401CCU6 "Black Pill" (256 KB flash, 64 KB RAM)      | project files (see "Using a different board") |
| LED pin       | **PC13**                                                  | `Core/Inc/board_config.h` |
| LED wiring    | active-low (pin LOW = LED on)                             | `Core/Inc/board_config.h` |
| Blink         | 1000 ms period → 1 Hz; error blink 200 ms                 | `Core/Inc/board_config.h` |
| Clock         | 25 MHz crystal (HSE) → PLL → 84 MHz                       | `LED_Blink.ioc` |
| Debug / flash | SWD (PA13 = SWDIO, PA14 = SWCLK)                          | `LED_Blink.ioc` |
| Drivers       | STM32CubeF4 V1.29.0 (HAL 1.8.6, CMSIS device 2.6.12)      | `Drivers/` |

## Changing the LED pin (the only file to edit: `Core/Inc/board_config.h`)

Open **`LED_Blink/Core/Inc/board_config.h`** and change these lines:

```c
#define LED_PORT_LETTER         C      // port letter: A, B, C, D, E or H (no quotes)
#define LED_PIN_NUMBER          13     // pin number: 0 .. 15
#define LED_ACTIVE_LOW          1      // 1 = LED lights when pin is LOW, 0 = when HIGH
```

The LED is on pin **P + letter + number**, so `C` + `13` = **PC13**.

| You want…                                                   | Set                                   |
|-------------------------------------------------------------|---------------------------------------|
| On-board Black Pill LED (default)                            | `C`, `13`, `LED_ACTIVE_LOW 1`         |
| External LED on PA5 (PA5 → resistor → LED → GND)             | `A`, `5`, `LED_ACTIVE_LOW 0`          |
| External LED on PB12 (PB12 → resistor → LED → GND)           | `B`, `12`, `LED_ACTIVE_LOW 0`         |
| Slower blink (2 s)                                           | `LED_BLINK_PERIOD_MS 2000U`           |

Then build and run again. That is all: `main.c`, `board_led.c` and the `.ioc` pick the
pin up automatically (the port clock is enabled for you).

- Do **not** use **PA13 / PA14** — they are the SWD programming pins; using them
  stops the ST-Link from reaching the chip.
- A wrong value fails the build with a clear message (e.g. pin 16 →
  `LED_PIN_NUMBER must be between 0 and 15`; letter `F` → `'GPIOF' undeclared`).
- The LED pin is intentionally **not** in `LED_Blink.ioc`. If you open the `.ioc` in
  CubeMX you will not see PC13 used — that is expected. Do not add it there, or there
  would be two places defining the LED.

## Using a different board

`board_config.h` changes pins and wiring on **this** chip (STM32F401CCU6). Any board with
an STM32F401CCU6 and a 25 MHz crystal works by only editing `board_config.h`.

A board with a **different chip** (F411 Black Pill, F103 Blue Pill, F446RE, …) needs a
project made for that chip, because the chip is built into the project files (`.ioc`,
`.cproject`, startup file, linker script, `Drivers/`):

1. STM32CubeIDE → **File → New → STM32 Project** → pick the new MCU (e.g. `STM32F411CEUx`)
   → name it → *Finish* (Targeted Language C, Executable).
2. In the `.ioc` that opens: **System Core → SYS → Debug: Serial Wire**;
   **RCC → HSE: Crystal/Ceramic Resonator** (if the board has a crystal); set the clock in
   *Clock Configuration*. Save → *Generate code*.
3. Copy from LED_Blink into the new project:
   `Core/Inc/board_config.h`, `Core/Inc/board_led.h`, `Core/Src/board_led.c`.
4. In the new `main.c`, inside the `USER CODE` blocks, add the same lines as LED_Blink:
   `#include "board_led.h"` (Includes), `Board_LED_Init();` (block 2),
   `Board_LED_Toggle(); HAL_Delay(LED_BLINK_PERIOD_MS / 2U);` (WHILE loop).
5. Set the LED pin for that board in `board_config.h` and update `BOARD_NAME`.
   F1-series chips (Blue Pill) use `stm32f1xx_hal.h`: change the `#include` in `board_led.h`.

## What you need

- STM32CubeIDE **1.13 or newer** (any OS).
- An **ST-Link V2** (the small USB dongle) and 4 jumper wires,
  *or* just a USB-C cable if you flash over USB DFU (see below).

## 1. Import the project

1. Clone the repo: `git clone https://github.com/PranavAdlinge/STMCube_Projects.git`
2. Open STM32CubeIDE (any workspace).
3. **File → Import… → General → Existing Projects into Workspace → Next**.
4. *Select root directory* → **Browse** → pick the `LED_Blink` folder inside the clone.
5. Make sure **`LED_Blink`** is ticked and **"Copy projects into workspace" is NOT ticked**
   (so you keep working inside the git clone).
6. **Finish**.

## 2. Build

Select the project and click the hammer (**Project → Build Project**).
The console ends with `Build Finished. 0 errors, 0 warnings.` and a size table.

## 3. Flash and run

### Option A — ST-Link V2 (recommended, also lets you debug)

Wire the ST-Link to the 4-pin header at the end of the Black Pill:

| ST-Link | Black Pill |
|---------|------------|
| 3.3V    | 3V3        |
| SWDIO   | DIO        |
| SWCLK   | CLK (SCK)  |
| GND     | GND        |

Then **Run → Run As → STM32 C/C++ Application → OK** (first time only; afterwards just the green ▶).
If CubeIDE offers to upgrade the ST-Link firmware, accept.

The LED (blue, next to PC13 by default) blinks once per second.

### Option B — USB-C only (DFU, no ST-Link)

1. Install **STM32CubeProgrammer**.
2. Plug the Black Pill in with USB-C.
3. Hold **BOOT0**, tap **NRST**, release **BOOT0** → the board is now in USB DFU mode.
4. In CubeProgrammer pick **USB → Connect**, open `LED_Blink/Debug/LED_Blink.elf`, **Download**.
5. Tap **NRST**. The LED blinks.

## Troubleshooting

| Symptom | Cause / fix |
|---------|-------------|
| LED blinks **fast** (~5 times/s) | `Error_Handler()` ran — usually the 25 MHz crystal did not start. Check the board is a 25 MHz-crystal Black Pill. |
| LED never lights | Check `LED_PORT_LETTER` / `LED_PIN_NUMBER` in `board_config.h` match where the LED is; for an external LED try flipping `LED_ACTIVE_LOW`; press NRST, check power. |
| LED is always on / always off but code runs | `LED_ACTIVE_LOW` is wrong for how the LED is wired, or the LED is on a different pin. |
| "No ST-Link detected" / "Target not found" | Check the 4 SWD wires and that 3V3 + GND are connected. Try **Run → Debug Configurations → Debugger → Reset behaviour: Connect under reset**. |
| CubeIDE asks to download/migrate firmware when opening `LED_Blink.ioc` | Only needed if you want to change clocks/peripherals in CubeMX. Building never needs the `.ioc`. |

## Project layout

| File | What it is |
|------|------------|
| `Core/Inc/board_config.h` | **All board settings** (LED pin, wiring, timing). Edit this. |
| `Core/Inc/board_led.h`, `Core/Src/board_led.c` | LED on/off/toggle using `board_config.h`. |
| `Core/Src/main.c` | Clock setup + blink loop. |
| `LED_Blink.ioc` | STM32CubeMX config (chip, clock, SWD). |
| `Drivers/` | ST HAL + CMSIS (do not edit). |

## Changing the code

In CubeMX-generated files (`main.c`, `stm32f4xx_it.c`, `stm32f4xx_hal_msp.c`, …) write code
only between `/* USER CODE BEGIN ... */` and `/* USER CODE END ... */`. If someone
regenerates code from `LED_Blink.ioc`, everything outside those blocks is overwritten.
`board_config.h` and `board_led.c/.h` are hand-written and are never touched by CubeMX.
