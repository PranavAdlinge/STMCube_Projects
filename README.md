# STMCube_Projects
A Repository to host all of our STM Cube Projects

| Project                    | Board                      | What it does                     |
|----------------------------|----------------------------|----------------------------------|
| [LED_Blink](LED_Blink/)    | STM32F401CCU6 Black Pill   | Blinks the PC13 LED at 1 Hz      |
| [Trolley](Trolley/)        | 2 × STM32F401CCU6 Black Pill | Wireless BLDC trolley: joystick remote (`Trolley_Transmitter`) + motor board (`Trolley_Receiver`), task-by-task programs |

## Opening a project in STM32CubeIDE

1. `git clone https://github.com/PranavAdlinge/STMCube_Projects.git`
2. STM32CubeIDE → **File → Import → General → Existing Projects into Workspace**.
3. Browse to the project folder (e.g. `LED_Blink`, or `Trolley` to get both trolley projects),
   leave **"Copy projects into workspace" unticked**, **Finish**.
4. Build (hammer), then **Run → Run As → STM32 C/C++ Application**.

## Changing the board or a pin

Every project keeps all board settings in **one file: `<Project>/Core/Inc/board_config.h`**.

- **Move the LED** in LED_Blink: edit `LED_PORT_LETTER` and `LED_PIN_NUMBER` in
  [`LED_Blink/Core/Inc/board_config.h`](LED_Blink/Core/Inc/board_config.h)
  (`C` + `13` = PC13). Details and examples: [LED_Blink/README.md](LED_Blink/README.md#changing-the-led-pin-the-only-file-to-edit-coreincboard_configh).
- **Trolley**: each board has its own file, `Trolley/Trolley_Transmitter/Core/Inc/board_config.h`
  and `Trolley/Trolley_Receiver/Core/Inc/board_config.h`. The task to run (0..5) is chosen
  once for both boards in `Trolley/Common/Inc/select_task.h`. See [Trolley/README.md](Trolley/README.md).
- **A different chip** (F411, F103, F446…) needs its own project; steps in
  [LED_Blink/README.md → Using a different board](LED_Blink/README.md#using-a-different-board).

Each project folder has its own README with wiring and troubleshooting.
See [AGENTS.md](AGENTS.md) for the boards we have and the rules every project follows.
