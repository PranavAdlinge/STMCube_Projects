# LED_Blink — STM32F401CCU6 Black Pill

Starter project: blinks the on-board LED (PC13) once per second.
It is a complete STM32CubeIDE project — HAL and CMSIS drivers are included,
so there is nothing to generate or download after cloning.

| Item          | Value                                                     |
|---------------|-----------------------------------------------------------|
| Board         | STM32F401CCU6 "Black Pill" (256 KB flash, 64 KB RAM)      |
| Clock         | 25 MHz crystal (HSE) → PLL → 84 MHz                       |
| LED           | PC13, **active-low** (pin LOW = LED on)                   |
| Blink         | toggle every 500 ms → 1 Hz                                |
| Debug / flash | SWD (PA13 = SWDIO, PA14 = SWCLK)                          |
| Drivers       | STM32CubeF4 V1.29.0 (HAL 1.8.6, CMSIS device 2.6.12)      |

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

The blue LED next to PC13 blinks once per second.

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
| LED never lights | Wrong board/pin, or the program is not running: press NRST, check power. |
| "No ST-Link detected" / "Target not found" | Check the 4 SWD wires and that 3V3 + GND are connected. Try **Run → Debug Configurations → Debugger → Reset behaviour: Connect under reset**. |
| CubeIDE asks to download/migrate firmware when opening `LED_Blink.ioc` | Only needed if you want to change pins/clocks in CubeMX. Building never needs the `.ioc`. |

## Changing the code

Write code only between `/* USER CODE BEGIN ... */` and `/* USER CODE END ... */`
comments. If someone regenerates code from `LED_Blink.ioc`, everything outside
those blocks is overwritten.
