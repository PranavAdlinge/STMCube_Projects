# Trolley — Task 0: Check the boards

This branch holds **only Task 0** of the trolley project: a first check that both
Black Pill boards work. It is a cut-down copy of the full project (branch `main`),
with only the files Task 0 needs. Each project is complete on its own: there is no
shared `Common` folder.

There are **two boards**, both **STM32F401CCU6 "Black Pill"**:

- **The Remote** (hand-held, joysticks) — project **`Trolley_Transmitter`**.
- **The Trolley board** (on the trolley, motor drivers) — project
  **`Trolley_Receiver`**.

**What Task 0 checks on each board:** the program starts and runs at 84 MHz, the
LED blinks, the buttons are read, and text messages come out on a serial
terminal. On the Trolley board the motors are held **off** the whole time.

---

## Contents

1. [What you need](#1-what-you-need)
2. [Words used in this guide](#2-words-used-in-this-guide)
3. [Open the projects in STM32CubeIDE (one time only)](#3-open-the-projects-in-stm32cubeide-one-time-only)
4. [Build and flash a board](#4-build-and-flash-a-board)
5. [How to read the messages from a board](#5-how-to-read-the-messages-from-a-board)
6. [Wiring for Task 0](#6-wiring-for-task-0)
7. [Task 0 — steps and checks](#7-task-0--steps-and-checks)
8. [When something does not work](#8-when-something-does-not-work)
9. [Where everything is (folder map)](#9-where-everything-is-folder-map)

---

## 1. What you need

- The two Black Pill boards.
- A computer with **STM32CubeIDE** (version 1.13 or newer).
- An **ST-Link V2** programmer, *or* a USB-C cable (see [section 4](#4-build-and-flash-a-board)).
- A **USB-to-serial adapter** that works with 3.3 V (for example CP2102, CH340 or
  FT232). One adapter is enough; you can move it from one board to the other.
- A **terminal program**, for example PuTTY, Tera Term, or the Arduino Serial
  Monitor.

The motor battery is **not** needed for Task 0.

---

## 2. Words used in this guide

| Word | Meaning |
|------|---------|
| **Remote** | The hand-held board with the joysticks. Project `Trolley_Transmitter`. |
| **Trolley board** | The board on the trolley that controls the motors. Project `Trolley_Receiver`. |
| **Pin names (PA5, PB10 …)** | Each pin of the Black Pill has a name printed next to it: a letter group (A, B, C) and a number. **PA5** = group A, pin 5. |
| **Build** | Turn the code into a program the board can run. |
| **Flash** | Copy the built program into a board. |
| **Terminal** | A program on the computer that shows the text a board sends. You can also type keys in it to give the board commands. |
| **NRST** | The reset button on the Black Pill. |
| **KEY** | The user button on the Black Pill (on pin PA0). |

---

## 3. Open the projects in STM32CubeIDE (one time only)

1. Get the code: `git clone https://github.com/PranavAdlinge/STMCube_Projects.git`
   (or download it as a ZIP from GitHub and unzip it).
2. Open STM32CubeIDE.
3. Click **File → Import…**
4. Choose **General → Existing Projects into Workspace**, then click **Next**.
5. Next to *Select root directory*, click **Browse** and choose the **`Trolley`**
   folder.
6. You will see two projects: **`Trolley_Transmitter`** and **`Trolley_Receiver`**.
   Tick **both**.
7. Click **Finish**.

**Check:** click on a project and press the **hammer** button (Build). The
window at the bottom (*Console*) should end with `0 errors`.

---

## 4. Build and flash a board

Do this once for the Remote (`Trolley_Transmitter`) and once for the Trolley
board (`Trolley_Receiver`).

### Build

Click the project, then click the **hammer** button. Wait for `0 errors`.

### Flash the board

*With an ST-Link (recommended):*

1. Connect the ST-Link to the 4 pins at the end of the Black Pill:

   | ST-Link | Black Pill |
   |---------|------------|
   | 3.3V | 3V3 |
   | SWDIO | DIO |
   | SWCLK | CLK |
   | GND | GND |

2. Click **Run → Run As → STM32 C/C++ Application → OK**. (After the first time,
   just click the green ▶ button.)
3. When the bottom window says `Download verified successfully`, the board
   restarts with the new program.

*With only a USB-C cable:*

1. Install **STM32CubeProgrammer** (free, from ST).
2. Plug the Black Pill into the computer with USB-C.
3. Hold the **BOOT0** button, tap the **NRST** button, then let go of **BOOT0**.
   (The board is now waiting for a program.)
4. In STM32CubeProgrammer choose **USB → Connect**.
5. Open the file `Debug/Trolley_Transmitter.elf` (or `Debug/Trolley_Receiver.elf`)
   from the project folder and click **Download**.
6. Tap **NRST** to start the new program.

---

## 5. How to read the messages from a board

Each board sends text messages that tell you what it is doing. You read them with
the USB-to-serial adapter and a terminal program. **The messages are how you check
the result.**

> The **USB-C socket on the Black Pill is NOT used for messages.** You must use
> the USB-to-serial adapter.

**Connect the adapter** (only 3 wires). Note that TX goes to RX and RX to TX
(the "talk" wire of one side goes to the "listen" wire of the other):

| Adapter pin | Remote | Trolley board |
|-------------|--------|---------------|
| RX | **PA9** | **PA2** |
| TX | **PA10** | **PA3** |
| GND | GND | GND |

(The pins are different on the two boards because some pins are already used for
other things.)

**Set up the terminal program:**

- Choose the COM port of the adapter. (On Windows, look in *Device Manager →
  Ports*.)
- Speed (baud rate): **115200**
- Data bits **8**, parity **none**, stop bits **1**, flow control **none**.

**Check:** press the **NRST** button on the Black Pill. You should see a block of
text like this:

```
==============================================================
 Trolley TRANSMITTER  -  Task 0: STM32 validation
==============================================================
 Board      : STM32F401CCU6 Black Pill
 Core clock : 84000000 Hz (expected 84000000)
 ...
 Reset by   : NRST pin (reset button)
```

It shows which board it is. Press **`h`** in the terminal to see the list of
keys you can use.

---

## 6. Wiring for Task 0

Task 0 only needs the serial adapter (see [section 5](#5-how-to-read-the-messages-from-a-board))
and, on the Remote, the two joystick buttons. The other parts (radio, joystick
X/Y, motor drivers) may stay connected; Task 0 does not use them, and it keeps the
motor drivers switched off.

**The Remote (`Trolley_Transmitter`):**

| What | Wire on the part | Pin on the Black Pill |
|------|------------------|-----------------------|
| Joystick 1 push button | B | **PA2** |
| Joystick 2 push button | B | **PA5** |
| Joystick power | V / G | **3V3** / GND (**not** 5V) |
| Serial adapter | RX / TX | **PA9** / **PA10** |
| Status light | — | PC13 (the LED on the board) |

> Do **not** press the **KEY** button on the Remote board. It is connected to PA0,
> the same pin as joystick 1 X.

**The Trolley board (`Trolley_Receiver`):**

| What | Wire on the part | Pin on the Black Pill |
|------|------------------|-----------------------|
| Serial adapter | RX / TX | **PA2** / **PA3** |
| Button | — | PA0 (the **KEY** button on the board) |
| Status light | — | PC13 (the LED on the board) |
| Motor driver 1 on/off (held at STOP) | EL | PA5 |
| Motor driver 2 on/off (held at STOP) | EL | PA6 |

All pins are set in `Core/Inc/board_config.h` of each project (the full wiring of
each board is listed there).

---

## 7. Task 0 — steps and checks

**Steps:**

1. Build and flash **both** boards ([section 4](#4-build-and-flash-a-board)).
2. Connect the serial adapter to the Remote. Open the terminal. Press **NRST**.
3. Do the checks below.
4. Move the serial adapter to the Trolley board and do the checks again.

**Keys in the terminal:** `l` = LED blinking on/off, `r` = reset the board,
`h` = help.

**Pass if:**

- [ ] The start text shows `Core clock : 84000000 Hz`.
- [ ] The LED on the board blinks once per second.
- [ ] Every second a line appears, like `uptime 5 s | main loop ... /s | ...`
- [ ] When you type a letter, for example `a`, the board replies
      `[UART] received 'a' (0x61)`.
- [ ] Pressing `l` stops the LED blinking; pressing `l` again starts it.
- [ ] **Remote:** pushing a joystick down (its button) prints
      `[GPIO] J1 button PRESSED` (or `J2`), and letting go prints `released`.
- [ ] **Trolley board:** pressing the **KEY** button prints `[GPIO] KEY PRESSED`.

On the Trolley board, the motors stay off during this task.

---

## 8. When something does not work

| Problem | What to do |
|---------|------------|
| No text in the terminal | Swap the adapter's RX and TX wires. Check that GND is connected. Check the baud rate is 115200. Remote: PA9/PA10. Trolley board: PA2/PA3. |
| LED blinks very fast (5 times per second) right after start, and no text | The board could not start its crystal (clock). Check that it is a 25 MHz Black Pill. |
| `Core clock` is not 84000000 | Same cause: the crystal did not start. Check the board type. |
| A joystick button never prints `PRESSED` | Check the B wire (PA2 for joystick 1, PA5 for joystick 2) and the joystick GND. |
| The project does not build | Make sure you imported from the `Trolley` folder and the build ends with `0 errors`. The `Drivers` folder must be there (it is part of this branch). |

---

## 9. Where everything is (folder map)

```
Trolley/
├── README.md                       this guide
├── Trolley_Transmitter/            THE REMOTE
│   ├── Core/Inc/board_config.h     pins of the Remote
│   ├── Core/Src/main.c             start-up: clock, LED, then the Task 0 program
│   ├── Core/Src/task0_validation.c Task 0 program
│   ├── Core/Src/joystick.c         reads the joystick buttons
│   ├── Core/Src/console.c          text messages on the serial port
│   ├── Core/Src/board_led.c        status LED
│   └── Trolley_Transmitter.ioc     CubeMX settings (clock, serial port, joystick inputs)
├── Trolley_Receiver/               THE TROLLEY BOARD
│   ├── Core/Inc/board_config.h     pins of the Trolley board
│   ├── Core/Inc/app_config.h       motor settings (motors stay off in Task 0)
│   ├── Core/Src/main.c             start-up: clock, LED, motors off, then Task 0
│   ├── Core/Src/task0_validation.c Task 0 program
│   ├── Core/Src/board_key.c        reads the KEY button
│   ├── Core/Src/motor.c            keeps the motor drivers switched off
│   ├── Core/Src/console.c          text messages on the serial port
│   ├── Core/Src/board_led.c        status LED
│   └── Trolley_Receiver.ioc        CubeMX settings (clock, serial port, motor outputs)
└── tools/compile_check.sh          builds both boards without STM32CubeIDE (for developers)
```
