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

## Starting the project

Create the `Trolley` STM32CubeIDE project in this folder with the same setup as
[`../LED_Blink`](../LED_Blink): MCU `STM32F401CCUx`, HSE 25 MHz crystal, SYSCLK 84 MHz,
SYS → Debug: Serial Wire, PC13 as `LED` output. Easiest way: copy
`LED_Blink/LED_Blink.ioc` here as `Trolley.ioc`, open it in STM32CubeIDE, add the
peripherals the trolley needs, and generate code (toolchain: STM32CubeIDE).
Commit the generated `Drivers/` folder so teammates can build right after cloning.
