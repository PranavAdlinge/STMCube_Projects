# Trolley

Firmware for the trolley project. Not started yet — this folder is a placeholder.

## Target board: STM32F401CCU6 "Black Pill"

| Item       | Value                                                  |
|------------|--------------------------------------------------------|
| MCU        | STM32F401CCU6 (Cortex-M4F, 84 MHz max)                 |
| Memory     | 256 KB flash, 64 KB RAM                                |
| Clock      | 25 MHz crystal (HSE) → PLL → 84 MHz                    |
| On-board   | LED on PC13 (active-low), KEY button on PA0, BOOT0, NRST, USB-C |
| Debug      | 4-pin SWD header: 3V3, DIO (PA13), CLK (PA14), GND     |
| Bus limits | APB1 ≤ 42 MHz, APB2 ≤ 84 MHz                           |

## Board configuration (same pattern as LED_Blink)

All trolley pins and board settings will live in **one file:
`Trolley/Core/Inc/board_config.h`**, exactly like
[`LED_Blink/Core/Inc/board_config.h`](../LED_Blink/Core/Inc/board_config.h).

- **Plain GPIO pins** (LEDs, motor direction/enable, relays, buzzers, switches):
  change them **only in `board_config.h`** (`<NAME>_PORT_LETTER` + `<NAME>_PIN_NUMBER`).
- **Peripheral pins** (PWM timers, UART, I2C, SPI, ADC, encoders): assigned in
  `Trolley.ioc` (CubeMX), listed in `board_config.h` for reference; to move one, change
  it in the `.ioc` and regenerate code.
- The pin table below must always match `board_config.h`.

| Function | Pin | Changed in |
|----------|-----|------------|
| Status LED | PC13 (active-low) | `board_config.h` |
| *(trolley pins to be added)* | | |

## Starting the project

1. Copy `LED_Blink/LED_Blink.ioc` here as `Trolley.ioc` (same MCU `STM32F401CCUx`,
   25 MHz HSE, 84 MHz SYSCLK, SYS → Debug: Serial Wire).
2. Open it in STM32CubeIDE, add the peripherals the trolley needs, set the project name to
   `Trolley`, toolchain STM32CubeIDE, and generate code.
3. Copy `board_config.h`, `board_led.h` and `board_led.c` from LED_Blink into
   `Trolley/Core/Inc` and `Trolley/Core/Src`, then add the trolley pins to `board_config.h`.
4. Commit the generated `Drivers/` folder so teammates can build right after cloning.

See [AGENTS.md](../AGENTS.md) for the full rules.
