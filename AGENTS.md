# AGENTS.md

Notes for anyone (people or coding agents) working in this repo. Read this before
changing or adding code.

## What this repo is

STM32CubeIDE projects for the team. Each top-level folder is one project, except `Trolley/`,
which holds two projects (one per board) plus a shared `Common/` folder.

| Folder       | Status       | Target board                  | Board settings file                |
|--------------|--------------|-------------------------------|------------------------------------|
| `LED_Blink/` | working      | STM32F401CCU6 Black Pill      | `LED_Blink/Core/Inc/board_config.h` |
| `Trolley/Trolley_Transmitter/` | Tasks 0, 1, 2, 4, 5 passed on hardware (Task 3 is receiver only); Task 5 to repeat with both motors | STM32F401CCU6 Black Pill (remote) | `Trolley/Trolley_Transmitter/Core/Inc/board_config.h` |
| `Trolley/Trolley_Receiver/`    | Tasks 0, 2, 3, 4 passed on hardware; Task 5 passed with driver 1 only (driver 2 not fitted yet) | STM32F401CCU6 Black Pill (trolley) | `Trolley/Trolley_Receiver/Core/Inc/board_config.h` |

## Boards the team has

| Board                     | MCU / memory                    | Crystal | User LED                   | Notes |
|---------------------------|---------------------------------|---------|----------------------------|-------|
| **STM32F401 Black Pill**  | STM32F401CCU6, 256 KB / 64 KB   | 25 MHz  | PC13, active-low           | **Used for the trolley and LED_Blink.** Both the project owner and the teammate who tests have this board. Max 84 MHz. |
| STM32F411 Black Pill      | STM32F411CEU6, 512 KB / 128 KB  | 25 MHz  | PC13, active-low           | Same pinout as F401; max 100 MHz. |
| STM32F103 Blue Pill       | STM32F103C8T6, 64 KB / 20 KB    | 8 MHz   | PC13, active-low           | Different HAL family (STM32F1). Many boards carry clone chips (CKS32/GD32) that STM32CubeIDE's ST-Link refuses to program. |
| STM32F446RE               | STM32F446RET6, 512 KB / 128 KB  | —       | —                          | Not used yet. |

Black Pill flashing: ST-Link V2 on the 4-pin SWD header (3V3, DIO = PA13, CLK = PA14, GND),
or USB-C DFU (hold BOOT0, tap NRST) with STM32CubeProgrammer.

## Board configuration: one file per project (applies to LED_Blink AND Trolley)

Every project keeps **all board-specific settings in one hand-written header,
`Core/Inc/board_config.h`**. A teammate who changes the board or moves a wire edits only
that file. Agents must keep it that way.

### How it works in LED_Blink (the reference implementation)

| File | Role | Who edits it |
|------|------|--------------|
| `Core/Inc/board_config.h` | `BOARD_NAME`, `LED_PORT_LETTER` + `LED_PIN_NUMBER` (e.g. `C` + `13` = PC13), `LED_ACTIVE_LOW`, blink periods. Derives `LED_GPIO_PORT`, `LED_GPIO_PIN`, `LED_GPIO_CLK_ENABLE()` by token pasting, and `#error`s on invalid values. | **People change settings here.** |
| `Core/Inc/board_led.h`, `Core/Src/board_led.c` | `Board_LED_Init/On/Off/Toggle()`. Enable the port clock, handle active-low vs active-high. Use only the names from `board_config.h`. | Only when adding LED features. |
| `Core/Src/main.c` | Calls `Board_LED_Init()` and `Board_LED_Toggle()` inside `USER CODE` blocks. No pin numbers. | Application logic only. |
| `LED_Blink.ioc` | MCU, clock (25 MHz HSE → 84 MHz), SWD. **The LED pin is deliberately NOT in the .ioc**, so CubeMX regeneration cannot reintroduce a second, conflicting pin definition. | Clock / peripheral changes. |

To move the LED: edit the two lines `LED_PORT_LETTER` / `LED_PIN_NUMBER` (and
`LED_ACTIVE_LOW` if the new LED is wired pin → resistor → GND). Nothing else.

### Rules agents must follow (all projects, Trolley included)

1. **No hard-coded pins outside `board_config.h`.** No `GPIOx`, `GPIO_PIN_n`,
   `__HAL_RCC_GPIOx_CLK_ENABLE()` for application pins in `.c` files. Use names defined in
   `board_config.h` (e.g. `LED_GPIO_PORT`, `MOTOR_LEFT_PWM_...`).
2. **Plain GPIO pins** (LEDs, buzzers, relays, motor direction, enable lines, limit switches,
   buttons) are defined only in `board_config.h` with the same `<NAME>_PORT_LETTER` /
   `<NAME>_PIN_NUMBER` pattern and the same `BOARD_CAT` derived macros, are initialised by a
   small hand-written module (like `board_led.c`), and are **left out of the `.ioc`**.
3. **Peripheral pins** (timer PWM, UART, I2C, SPI, ADC, encoder inputs) must be assigned in
   the `.ioc`, because CubeMX generates their alternate-function setup in `*_hal_msp.c`.
   For these, `board_config.h` still lists them as **documentation and handle names**
   (e.g. `#define MOTOR_PWM_TIMER htim3`, `#define MOTOR_PWM_LEFT_CHANNEL TIM_CHANNEL_1`
   with a comment `/* PA9, set in Trolley_Receiver.ioc */`), and the README says to change those
   pins in the `.ioc` and regenerate.
4. Every setting in `board_config.h` has a comment saying what it is, the allowed values and
   an example. Add `#error` checks for values that would break the build silently.
5. Hand-written files (`board_config.h`, `board_*.c/.h`) are not generated by CubeMX and
   must never be put inside CubeMX-generated regions. In generated files (`main.c`,
   `stm32f4xx_it.c`, `*_hal_msp.c`) write code only inside `/* USER CODE BEGIN ... */`.
6. When a pin or board setting changes, update the project's `README.md` pin table in the
   same commit.

### Changing the chip (a different board)

`board_config.h` covers pins and wiring. It cannot change the microcontroller: the chip is
fixed by the `.ioc`, `.cproject` (target MCU, `STM32F401xC` define), startup file, linker
script and `Drivers/`. To move a project to another chip (e.g. F411 Black Pill): create a
new STM32CubeIDE project for that MCU, set the crystal and SWD in CubeMX, generate, then copy
`board_config.h`, the `board_*.c/.h` modules and the `USER CODE` sections of `main.c`. The
steps are written out in `LED_Blink/README.md` → "Using a different board".

## Trolley project

Two boards, so two STM32CubeIDE projects in `Trolley/`, plus shared code:

| Folder | What | Peripherals in its `.ioc` |
|--------|------|---------------------------|
| `Trolley/Trolley_Transmitter/` | joystick remote | ADC1 IN0/1/3/4 (PA0, PA1, PA3, PA4), USART1 (PA9/PA10) |
| `Trolley/Trolley_Receiver/` | motor board | TIM1 CH1/CH2 PWM (PA8, PA9), USART2 (PA2/PA3) |
| `Trolley/Common/` | nRF24 driver, packet protocol, radio settings, console, LED | linked into both projects as the `Common` folder (`PARENT-1-PROJECT_LOC/Common` in `.project`, include `../../Common/Inc`) |

- Same clock (25 MHz HSE → 84 MHz) and SWD setup as LED_Blink; both `.ioc` files were
  derived from `LED_Blink.ioc`.
- The task program is chosen in ONE place for both boards: `TROLLEY_TASK` (0..5) in
  `Trolley/Common/Inc/select_task.h`. Do not add a task number anywhere else. Each
  `Core/Src/taskN_*.c` file starts with `#include "select_task.h"`, is wrapped in
  `#if (TROLLEY_TASK == N)` and implements `Task_Init()` / `Task_Loop()` (see
  `Common/Inc/trolley_task.h`). `main.c` only calls those. Every task number has a program
  on both boards: the board a task does not use runs `task3_not_used.c` (transmitter) /
  `task1_not_used.c` (receiver), which only blinks and prints a note. Per-board behaviour
  settings stay in each project's `Core/Inc/app_config.h`.
- Radio command path: the transmitter's `command_tx.c` (joysticks → `remote.c` mixing →
  nRF24, every `RADIO_SEND_PERIOD_MS`) and the receiver's `command_rx.c` (receive, validate,
  link timeout). Task 4 and Task 5 on each board use these and only add printing / motor
  control.
- The nRF24 is on PB5–PB9, which is not a hardware SPI pin set, so `Common/Src/nrf24.c` uses
  software SPI on plain GPIO. The pins are plain GPIO in `board_config.h`, not in the `.ioc`.
- Motor EL / Z/F / Signal are plain GPIO. The Signal EXTI handlers are defined in
  `Trolley_Receiver/Core/Src/motor.c`, with names derived from the pin numbers. Do not
  also enable those EXTI lines in the `.ioc`.
- Motor hardware: two JYQD_V7.3E2 drivers (15–36 V DC, 15 A continuous; EL high/open = run,
  Z/F high/open = forward, VR PWM 1–20 kHz) and two Robokits RKI-9013 hub motors (36 V,
  350 W, 25 pole pairs -> `MOTOR_SIGNAL_PULSES_PER_REV` 75, wheel ~250 mm ->
  `WHEEL_DIAMETER_MM`). Motor wiring on both drivers: MA/Ha blue, MB/Hb green, MC/Hc yellow
  (blue and yellow swapped on both connectors, so each motor turns the other way; hence
  `MOTOR1_DIR_INVERT` 1, `MOTOR2_DIR_INVERT` 0). The receiver only reverses a wheel once its Signal pulses have stopped
  (`MOTOR_REVERSE_DELAY_MS` 3000, capped by `MOTOR_REVERSE_MAX_WAIT_MS` 6000). Task 3 is
  limited to `TASK3_MAX_PERCENT` 30; the trolley (`MOTOR_MAX_SPEED_PERCENT`) stays at 100.
- Drive layout: two motor wheels (left = driver 1, right = driver 2 by default) and free
  swivel wheels at the front, so steering is differential (wheel speed difference). The
  joystick → wheel mixing is in `Trolley_Transmitter/Core/Src/remote.c`; its options
  (`DRIVE_MODE`, `STEERING_PERCENT`, `SPIN_ON_SPOT`, `REVERSE_STEERING_LIKE_CAR`) are in the
  transmitter's `app_config.h`.
- Anything both boards must agree on (radio settings, packet format) lives in `Common/`
  only.
- Hardware test status (2026-12-16): Task 0 passed on both boards, Task 1 passed, Task 2
  passed (99 % delivered, bad 0), Task 3 passed (both motors: on/off, speed, direction,
  reverse), Task 4 passed, Task 5 passed with only motor driver 1 / left wheel fitted (Signal on
  PB2). Still to do: heatsinks on the drivers, Task 3 for driver 2, Task 5 again with both motors. Open point: the joystick X/Y orientation inside the remote case is not confirmed yet;
  re-check with Task 1 after mounting (swap `JOYn_X/Y_ADC_CHANNEL` or set `JOYn_*_INVERT` in the
  transmitter's `board_config.h`, then recalibrate). The live progress table is in
  `Trolley/README.md`, section 2 → "Test progress"; keep it updated.
- `Trolley/README.md` holds the pin tables for both boards. Keep them in sync with the
  `board_config.h` files.
- Compile-check: `Trolley/tools/compile_check.sh` builds every task of both boards with the
  `.cproject` flags (see "Repo rules" below).

## Repo rules

- **Clone → import → build → run must work with no extra steps.** A teammate imports a
  project with *File → Import → Existing Projects into Workspace* and runs it. So:
  - Commit the `Drivers/` folder (HAL + CMSIS). Do not rely on a local STM32Cube repository.
  - No absolute paths in `.project` / `.cproject` / linker settings; use `../...` and
    `${workspace_loc:/${ProjName}/...}`.
  - Project folder name == Eclipse project name (`<name>` in `.project`) == `.ioc` name.
- Keep the `.ioc` in sync with the code so CubeMX regeneration does not undo work.
- Do not commit build output (`Debug/`, `Release/`) or per-machine IDE files (`.settings/`,
  `*.launch`); see `.gitignore`.
- STM32F401 clock limits: SYSCLK ≤ 84 MHz, APB1 ≤ 42 MHz, APB2 ≤ 84 MHz, flash latency 2 at 84 MHz.
- No STM32CubeIDE is installed on the project owner's dev machine where agents run, so
  changes cannot be built in the IDE there; compile-check with `arm-none-eabi-gcc` using the
  same flags as `.cproject` (sources under `Core/` and `Drivers/`, defines `USE_HAL_DRIVER`,
  `STM32F401xC`, `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb`, linker script
  `STM32F401CCUX_FLASH.ld`), and have a teammate confirm on hardware. For the trolley,
  `Trolley/tools/compile_check.sh` does exactly this for every task program.
