# AGENTS.md

Notes for anyone (people or coding agents) working in this repo.

## What this repo is

STM32CubeIDE projects for the team. Each top-level folder is one project.

| Folder       | Status       | Target board                  |
|--------------|--------------|-------------------------------|
| `LED_Blink/` | working      | STM32F401CCU6 Black Pill      |
| `Trolley/`   | not started  | STM32F401CCU6 Black Pill      |

## Boards the team has

| Board                     | MCU / memory                    | Crystal | User LED                   | Notes |
|---------------------------|---------------------------------|---------|----------------------------|-------|
| **STM32F401 Black Pill**  | STM32F401CCU6, 256 KB / 64 KB   | 25 MHz  | PC13, active-low           | **Used for the trolley and LED_Blink.** Both the project owner and the teammate who tests have this board. Max 84 MHz. |
| STM32F411 Black Pill      | STM32F411CEU6, 512 KB / 128 KB  | 25 MHz  | PC13, active-low           | Same pinout as F401; max 100 MHz. |
| STM32F103 Blue Pill       | STM32F103C8T6, 64 KB / 20 KB    | 8 MHz   | PC13, active-low           | Different HAL family (STM32F1). Many boards carry clone chips (CKS32/GD32) that STM32CubeIDE's ST-Link refuses to program. |
| STM32F446RE               | STM32F446RET6, 512 KB / 128 KB  | —       | —                          | Not used yet. |

Black Pill flashing: ST-Link V2 on the 4-pin SWD header (3V3, DIO = PA13, CLK = PA14, GND),
or USB-C DFU (hold BOOT0, tap NRST) with STM32CubeProgrammer.

## Rules for projects in this repo

- **Clone → import → build → run must work with no extra steps.** A teammate imports a
  project with *File → Import → Existing Projects into Workspace* and runs it. So:
  - Commit the `Drivers/` folder (HAL + CMSIS). Do not rely on a local STM32Cube repository.
  - No absolute paths in `.project` / `.cproject` / linker settings; use `../...` and
    `${workspace_loc:/${ProjName}/...}`.
  - Project folder name == Eclipse project name (`<name>` in `.project`) == `.ioc` name.
- Keep the `.ioc` in sync with the code so CubeMX regeneration does not undo work.
- Write code only inside `/* USER CODE BEGIN ... */ ... /* USER CODE END ... */` in
  CubeMX-generated files (`main.c`, `stm32f4xx_it.c`, `*_hal_msp.c`, ...).
- Do not commit build output (`Debug/`, `Release/`) or per-machine IDE files (`.settings/`,
  `*.launch`); see `.gitignore`.
- STM32F401 clock limits: SYSCLK ≤ 84 MHz, APB1 ≤ 42 MHz, APB2 ≤ 84 MHz, flash latency 2 at 84 MHz.
- No STM32CubeIDE is installed on the project owner's dev machine where agents run, so
  changes cannot be built in the IDE there; compile-check with `arm-none-eabi-gcc` using the
  same flags as `.cproject`, and have a teammate confirm on hardware.
