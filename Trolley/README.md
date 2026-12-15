# Trolley — Hand-over Guide

This folder has the code for a trolley that you drive by radio. It moves on two
electric wheels.

There are **two boards**:

- **The Remote.** You hold it in your hand. It has two joysticks and a radio
  module. Its project is **`Trolley_Transmitter`**.
- **The Trolley board.** It sits on the trolley. It has a radio module and two
  motor drivers (one for each wheel). Its project is **`Trolley_Receiver`**.

Both boards are the same type: **STM32F401CCU6 "Black Pill"**.

The work is split into **6 tasks (Task 0 to Task 5)**. Each task has its own small
program. You test the tasks one after the other. When all tasks pass, the trolley
is finished.

---

## Contents

1. [The task order](#1-the-task-order)
2. [What you need](#2-what-you-need)
3. [Words used in this guide](#3-words-used-in-this-guide)
4. [Open the projects in STM32CubeIDE](#4-open-the-projects-in-stm32cubeide)
5. [How to choose a task and put it on a board](#5-how-to-choose-a-task-and-put-it-on-a-board)
6. [How to see the messages from a board](#6-how-to-see-the-messages-from-a-board)
7. [Wiring](#7-wiring)
8. [Task 0 — Check the boards](#task-0--check-the-boards)
9. [Task 1 — Joysticks](#task-1--joysticks)
10. [Task 2 — Radio link](#task-2--radio-link)
11. [Task 3 — Motors](#task-3--motors)
12. [Task 4 — Joystick commands over the radio](#task-4--joystick-commands-over-the-radio)
13. [Task 5 — The complete trolley](#task-5--the-complete-trolley)
14. [Settings you may need to change](#14-settings-you-may-need-to-change)
15. [When something does not work](#15-when-something-does-not-work)
16. [Where everything is (folder map)](#16-where-everything-is-folder-map)
17. [Rules for changing the code](#17-rules-for-changing-the-code)

---

## 1. The task order

Do the tasks **in this order**. Do not go to the next task until the current one
passes.

| Order | Task | What it tests | Program on the Remote | Program on the Trolley board |
|:-----:|------|---------------|:---------------------:|:----------------------------:|
| 1st | **Task 0** – Check the boards | The board works, the LED blinks, messages come out | Task 0 | Task 0 |
| 2nd | **Task 1** – Joysticks | The joysticks give correct numbers | Task 1 | *(not used)* |
| 3rd | **Task 2** – Radio link | The two radio modules can talk to each other | Task 2 | Task 2 |
| 4th | **Task 3** – Motors | The motor drivers start, stop, change speed and turn both ways | *(not used)* | Task 3 |
| 5th | **Task 4** – Joystick commands over the radio | Joystick moves are sent by radio and read correctly. **Motors stay off.** | Task 4 | Task 4 |
| 6th | **Task 5** – The complete trolley | You drive the trolley with the joysticks | Task 5 | Task 5 |

**Important:**

- When both boards are used, put the **same task number** on both boards.
- Task 1 only uses the Remote. Task 3 only uses the Trolley board.
- Start with **Task 0**. This is also what both boards are set to when you
  download the code.

---

## 2. What you need

- The two Black Pill boards, already wired (see [Wiring](#7-wiring)).
- A computer with **STM32CubeIDE** (version 1.13 or newer).
- An **ST-Link V2** programmer, *or* a USB-C cable (see [section 5](#5-how-to-choose-a-task-and-put-it-on-a-board)).
- A **USB-to-serial adapter** that works with 3.3 V (for example CP2102, CH340 or
  FT232). You need it to read the messages from a board. One adapter is enough;
  you can move it between the boards.
- A **terminal program** on the computer, for example PuTTY, Tera Term, or the
  Arduino Serial Monitor.
- A **multimeter**.
- Something to **lift the trolley** so the wheels do not touch the ground during
  the motor tests.
- The motor battery for the trolley.

---

## 3. Words used in this guide

| Word | Meaning |
|------|---------|
| **Remote** | The hand-held board with the joysticks. Project `Trolley_Transmitter`. |
| **Trolley board** | The board on the trolley that controls the motors. Project `Trolley_Receiver`. |
| **Flash** | Copy a program into a board. |
| **Terminal** | A program on the computer that shows text sent by a board. You can also type keys in it to send commands to the board. |
| **Motor driver** | The green board (JYQD_V7.3E2) that powers one wheel motor. There are two: driver 1 and driver 2. |
| **EL** | A pin on the motor driver. It turns the motor **on (RUN)** or **off (STOP)**. |
| **Z/F** | A pin on the motor driver. It sets the **direction**: forward or reverse. |
| **VR** | A pin on the motor driver. It sets the **speed**. |
| **Signal** | A pin on the motor driver. It sends pulses while the motor turns, so we can measure the speed (RPM). |
| **RPM** | Revolutions per minute: how many full turns the wheel makes in one minute. |
| **Armed** | The trolley is allowed to move. |
| **Disarmed** | The trolley is not allowed to move. The motors stay off. |
| **Failsafe** | If the radio signal is lost, the trolley stops by itself. |
| **‰ (per mille)** | Parts of a thousand. Speed 1000 ‰ = 100 %, speed 500 ‰ = 50 %. |

---

## 4. Open the projects in STM32CubeIDE

You only do this once.

1. Get the code: `git clone https://github.com/PranavAdlinge/STMCube_Projects.git`
2. Open STM32CubeIDE.
3. Click **File → Import…**
4. Choose **General → Existing Projects into Workspace**, then click **Next**.
5. Next to *Select root directory*, click **Browse** and choose the **`Trolley`**
   folder.
6. You will see two projects: **`Trolley_Transmitter`** and **`Trolley_Receiver`**.
   Tick **both**.
7. Make sure **"Copy projects into workspace" is NOT ticked.** (Both projects use
   the shared `Common` folder. Copying breaks that link.)
8. Click **Finish**.

To check that it works, click on a project and press the **hammer** button
(Build). The bottom window should end with `0 errors`.

---

## 5. How to choose a task and put it on a board

Every time you change the task, do these steps **for each board you need**.

**Step 1 — Choose the task number**

1. In STM32CubeIDE, open the project:
   - Remote: `Trolley_Transmitter`
   - Trolley board: `Trolley_Receiver`
2. Open the file **`Core/Inc/app_config.h`**.
3. Find this line and change the number:

   ```c
   #define TROLLEY_TASK            0
   ```

   For example, for Task 2 write `2`.
4. Save the file (**Ctrl+S**).

If you choose a task that does not belong on that board (for example Task 3 on the
Remote), the build stops with a clear error message telling you which board to use.

**Step 2 — Build**

Click the project, then click the **hammer** button. Wait for `0 errors`.

**Step 3 — Flash the board**

*With an ST-Link (recommended):*

1. Connect the ST-Link to the 4 pins at the end of the Black Pill:
   3.3V → 3V3, SWDIO → DIO, SWCLK → CLK, GND → GND.
2. Click **Run → Run As → STM32 C/C++ Application → OK**. (After the first time,
   just click the green ▶ button.)

*With only a USB-C cable:*

1. Install **STM32CubeProgrammer**.
2. Plug the Black Pill into the computer with USB-C.
3. Hold the **BOOT0** button, tap the **NRST** button, then let go of **BOOT0**.
4. In STM32CubeProgrammer choose **USB → Connect**.
5. Open the file `Debug/Trolley_Transmitter.elf` (or `Debug/Trolley_Receiver.elf`)
   from the project folder and click **Download**.
6. Tap **NRST**.

---

## 6. How to see the messages from a board

Each board sends text messages through a serial port. You read them with the
USB-to-serial adapter and a terminal program.

> The **USB-C socket on the Black Pill is NOT the serial port.** You must use the
> USB-to-serial adapter.

**Connect the adapter** (only 3 wires):

| Adapter pin | Remote | Trolley board |
|-------------|--------|---------------|
| RX | **PA9** | **PA2** |
| TX | **PA10** | **PA3** |
| GND | GND | GND |

(The pins are different on the two boards because some pins are already used for
other things.)

**Set up the terminal program:**

- Choose the COM port of the adapter.
- Speed (baud rate): **115200**
- Data bits **8**, parity **none**, stop bits **1**, flow control **none**.

**Check it:** press the **NRST** button on the Black Pill. You should see a block
of text like this:

```
==============================================================
 Trolley TRANSMITTER  -  Task 0: STM32 validation
==============================================================
 Board      : STM32F401CCU6 Black Pill
 Core clock : 84000000 Hz (expected 84000000)
 ...
 Reset by   : NRST pin (reset button)
```

It shows which board it is and which task is running. In every task, press
**`h`** in the terminal to see the list of keys you can use.

---

## 7. Wiring

**All GND (ground) wires must be connected together:** the Black Pill GND, the GND
of both motor drivers, and the minus (−) of the motor battery. If GND is not shared,
the motors will not work correctly.

### 7.1 The Remote (`Trolley_Transmitter`)

| What | Wire on the part | Pin on the Black Pill |
|------|------------------|-----------------------|
| Radio module CE | CE | **PB9** |
| Radio module CSN | CSN | **PB8** |
| Radio module SCK | SCK | **PB7** |
| Radio module MOSI | MO | **PB6** |
| Radio module MISO | MI | **PB5** |
| Radio module power | VCC / GND | **5V** / GND |
| Joystick 1 left-right | X | **PA0** |
| Joystick 1 forward-back | Y | **PA1** |
| Joystick 1 push button | B | **PA2** |
| Joystick 2 left-right | X | **PA3** |
| Joystick 2 forward-back | Y | **PA4** |
| Joystick 2 push button | B | **PA5** |
| Joystick power | V / G | **3V3** / GND (**not** 5V) |
| Serial adapter | RX / TX | **PA9** / **PA10** |
| Status light | — | PC13 (the LED on the board) |

> Do **not** press the **KEY** button on the Remote board. It is connected to PA0,
> the same pin as joystick 1 X, so it disturbs the joystick reading.

### 7.2 The Trolley board (`Trolley_Receiver`)

| What | Wire on the part | Pin on the Black Pill |
|------|------------------|-----------------------|
| Motor driver 1 — on/off | EL | **PA5** |
| Motor driver 1 — direction | Z/F | **PB10** |
| Motor driver 1 — speed pulses | Signal | **PB2** |
| Motor driver 1 — speed | VR | **PA9** |
| Motor driver 2 — on/off | EL | **PA6** |
| Motor driver 2 — direction | Z/F | **PB1** |
| Motor driver 2 — speed pulses | Signal | **PB0** |
| Motor driver 2 — speed | VR | **PA8** |
| Both motor drivers | GND | GND |
| Radio module CE / CSN / SCK / MOSI / MISO | CE / CSN / SCK / MO / MI | **PB9 / PB8 / PB7 / PB6 / PB5** |
| Radio module power | VCC / GND | **5V** / GND |
| Serial adapter | RX / TX | **PA2** / **PA3** |
| Emergency stop button | — | PA0 (the **KEY** button on the board) |
| Status light | — | PC13 (the LED on the board) |

Motor driver 1 is the **left** wheel and motor driver 2 is the **right** wheel.

### 7.3 Before you power the motors — safety checks

1. **Measure the Signal pins.** Turn a motor slowly and measure the voltage on the
   Signal wire of the driver with a multimeter. If it goes **above 3.3 V** (for
   example 5 V), add two resistors on each Signal wire before connecting it to
   the board: 10 kΩ in series, and 20 kΩ from the board pin to GND.
2. **PB2 pull-up.** If driver 1 never shows any speed pulses in Task 3, add a
   4.7 kΩ resistor from PB2 to 3V3. (PB2 has a resistor to GND on the Black Pill.)
3. **Extra stop safety (recommended).** The motor driver turns ON when its EL wire
   is not connected to anything. The code turns EL to STOP as soon as the board
   starts. To keep the motors stopped even while you are flashing the board, add a
   10 kΩ resistor from each EL pin (PA5 and PA6) to GND.
4. **Radio power.** If the radio stops working when the motors start, add a 100 µF
   capacitor across VCC and GND of the radio adapter.

### 7.4 How to move a wire to another pin

- For **most pins** (radio, buttons, LED, EL, Z/F, Signal): open
  `Core/Inc/board_config.h` of that board. Change the two lines for that pin, for
  example `NRF_CE_PORT_LETTER B` and `NRF_CE_PIN_NUMBER 9` mean PB9. Then build
  and flash.
- For **joystick X/Y pins, VR (speed) pins and serial pins**: these are set in the
  `.ioc` file (`Trolley_Transmitter.ioc` or `Trolley_Receiver.ioc`). Change the pin
  in CubeMX, click *Generate Code*, then update the comment in `board_config.h` and
  the tables in this README.

---

## Task 0 — Check the boards

**Goal:** Make sure both boards run, the LED works, the button works, and messages
come out on the terminal.

**Boards:** Remote = Task 0, Trolley board = Task 0.

**Steps:**

1. Set `TROLLEY_TASK 0` in both projects. Build and flash both boards.
2. Connect the serial adapter to the Remote. Open the terminal. Press **NRST**.
3. Do the checks below.
4. Move the serial adapter to the Trolley board and repeat.

**Pass if:**

- [ ] The start text shows `Core clock : 84000000 Hz`.
- [ ] The LED on the board blinks once per second.
- [ ] Every second a line appears, like `uptime 5 s | main loop ... /s | ...`
- [ ] When you type a letter, for example `a`, the board replies
      `[UART] received 'a' (0x61)`.
- [ ] Pressing `l` stops the LED blinking; pressing `l` again starts it.
- [ ] **Remote:** pushing a joystick down (its button) prints
      `[GPIO] J1 button PRESSED` (or `J2`), and releasing it prints `released`.
- [ ] **Trolley board:** pressing the **KEY** button prints `[GPIO] KEY PRESSED`.

On the Trolley board, the motors stay off during this task.

---

## Task 1 — Joysticks

**Goal:** Read the joystick values and measure the **minimum, maximum, centre and
dead-zone** of each joystick. The dead-zone is a small area around the centre that
counts as "not touched", so the trolley does not creep when nobody touches the
stick.

**Boards:** Remote = Task 1. The Trolley board is not used.

**Steps:**

1. Set `TROLLEY_TASK 1` in `Trolley_Transmitter`. Build and flash. Open the
   terminal.
2. **Do not touch the joysticks** while the board starts. For one second it
   measures where the centre is.
3. You now see 10 lines per second, like this:

   ```
   J1 X 2047 n   +0  Y 2051 n   +0  B- | J2 X 2040 n   +0  Y 2049 n   +0  B- | min/max ...
   ```

   - The first number (for example `2047`) is the raw reading, from 0 to 4095.
   - `n` is the cleaned-up value, from −1000 to +1000. It is 0 when the stick is
     in the middle.
   - `B-` means the button is not pressed; `B*` means it is pressed.
4. Slowly move **each** joystick around its full circle 3 or 4 times. The
   `min/max` numbers fill in.
5. Let go of both sticks and press **`c`**. Do this about **5 times** (move the
   sticks, let go, press `c`). This measures how well the springs bring the stick
   back to the centre.
6. Press **`p`**. The board prints a block of text that starts with
   `/* ---- paste into Core/Inc/board_config.h, section 6 ---- */`.
7. Copy that block. Open `Trolley_Transmitter/Core/Inc/board_config.h`, find
   **section 6 (JOYSTICK CALIBRATION)** and replace the old values with the new
   ones.
8. Build and flash again. Check the values below.

**Pass if:**

- [ ] With the sticks released, every `n` value is `0`.
- [ ] At the end of each direction, `n` is close to `+1000` or `-1000`.
- [ ] Pushing a stick **forward** gives a **positive** `n` for Y.
- [ ] Pushing a stick **right** gives a **positive** `n` for X.
- [ ] Pressing each stick down shows `B*`.

If a direction gives the wrong sign (for example forward gives a negative number),
open `board_config.h`, find the matching line, for example `JOY1_Y_INVERT`, change
it from `0` to `1`, then build and flash again.

**Write down for the report:** the block printed by `p` (minimum, maximum, centre
of each axis and the dead-zone).

---

## Task 2 — Radio link

**Goal:** Check that the two radio modules can send and receive data.

**Boards:** Remote = Task 2, Trolley board = Task 2. Both must be on at the same
time.

**Steps:**

1. Set `TROLLEY_TASK 2` in **both** projects. Build and flash **both** boards.
2. Put the boards at least 1 metre apart.
3. Open the terminal on one board (you can move the adapter later to check the
   other one).

**What happens:** The Remote sends 20 numbered test messages per second. The
Trolley board receives them and checks that every message is complete and correct.

At the start, each board prints a table of its radio settings. The **channel**,
**data rate** and **address** must be the same on both boards.

Every second, the Remote prints:

```
[TX] seq   340 | sent 20 ok 20 (100%) no-ack  0 timeout 0 | retries avg 0.0 | total 100%
```

Every second, the Trolley board prints:

```
[RX] rx 20/s lost 0 bad 0 strong 20 | last seq   340 ... (100% delivered)
```

**Pass if:**

- [ ] Both boards print `[nRF24] module found and configured`.
- [ ] The Remote shows `ok 20 (100%)` or very close.
- [ ] The Trolley board shows `rx 20/s` and `bad 0`.
- [ ] Switch the Trolley board off: the Remote shows `no-ack 20`. Switch it on
      again: the Remote goes back to `ok 20` by itself.
- [ ] Walk away with the Remote. Note the distance where `lost` starts to go up.

The LED on the Trolley board flickers fast while messages arrive.

**Write down for the report:** success percentage at short distance, and the
distance where messages start to get lost.

---

## Task 3 — Motors

**Goal:** Check that each motor driver can be turned on and off, change speed, and
change direction, and measure how fast the wheel turns.

**Boards:** Trolley board = Task 3. The Remote is not used.

> ⚠️ **Lift the trolley so the wheels do not touch the ground.**
> In this task the speed can never go above **60 %**.
> To stop everything at once, press the **space bar** in the terminal or the
> **KEY** button on the Trolley board.

**Steps:**

1. Set `TROLLEY_TASK 3` in `Trolley_Receiver`. Build and flash. Open the terminal.
2. Connect the motor battery.
3. Use the keys below to control the motors.

| Key | What it does |
|-----|--------------|
| `1` | Control only motor driver 1 |
| `2` | Control only motor driver 2 |
| `3` | Control both drivers (this is the default) |
| `e` | Turn ON (enable) |
| `d` | Turn OFF (disable) |
| `+` | Faster (+5 %) |
| `-` | Slower (−5 %) |
| `0` | Speed to 0 |
| `m` | Speed to the test maximum (60 %) |
| `f` | Direction forward |
| `r` | Direction reverse |
| `a` | Run the automatic test (about 24 seconds) |
| space or `x` | **STOP everything now** |
| `h` | Show the key list |

Twice per second the board prints a line for each motor:

```
*M1 EL RUN  tgt  +300 out  +300 | sig  135 Hz  180 rpm (pulses 5120)
```

- `*` = this motor is selected.
- `EL RUN` / `EL STOP` = the motor is on / off.
- `tgt` = the speed you asked for; `out` = the speed sent right now
  (it changes slowly to the `tgt` value, so the motor does not jerk).
  Both are in ‰: `+300` = 30 % forward, `-300` = 30 % reverse.
- `rpm` = measured speed of the wheel.

**Do these checks in order:**

1. Press `e`, then press `+` a few times. → The motors start. RPM goes up each
   time.
2. Press `d` while the motors run. → The motors stop, even though the speed is
   still set. (This tests the on/off wire, EL.) Press `e` to start again.
3. Press `r`. → The motors slow down to 0, wait half a second, then run the other
   way.
4. Press `f`. Look at each wheel: it must turn the way that would move the trolley
   **forward**. If a wheel turns the wrong way, see the fix below.
5. Press space to stop. Press `a` for the automatic test. It runs the motors at
   +20, +40, +60, 0, −20, −40, −60 and 0 %, 3 seconds each, and prints a table
   at the end.
6. With the motors stopped (EL STOP) and the battery connected, turn one wheel
   **exactly one full turn by hand**. The `pulses` number should go up by about
   **45**.

**Pass if:**

- [ ] Each motor starts with `e` and stops with `d`.
- [ ] RPM goes up when speed goes up.
- [ ] `r` makes the motor turn the other way, after stopping first.
- [ ] With `f`, both wheels push the trolley forward.
- [ ] The automatic test table shows: 0 RPM at 0 %, more RPM at higher speed, and
      similar numbers forward and reverse.
- [ ] Space and the KEY button stop both motors at once.

**Fixes:**

- **A wheel turns the wrong way with `f`:** open
  `Trolley_Receiver/Core/Inc/board_config.h` and change `MOTOR1_DIR_INVERT` (for
  driver 1) or `MOTOR2_DIR_INVERT` (for driver 2): `0` becomes `1`, or `1`
  becomes `0`.
- **The motor runs when it should be off, and stops when it should run:** change
  `MOTOR_EL_RUN_LEVEL` from `1` to `0`.
- **One full wheel turn is not 45 pulses:** set `MOTOR_SIGNAL_PULSES_PER_REV` to
  the number you counted, so the RPM is correct.

**Write down for the report:** the automatic test table (speed vs RPM for both
motors).

---

## Task 4 — Joystick commands over the radio

**Goal:** The Remote turns the joystick positions into driving commands — **speed**,
**direction** and **velocity** — and sends them by radio. The Trolley board reads
the commands and checks them. **The motors stay off in this task.**

**Boards:** Remote = Task 4, Trolley board = Task 4.

**Steps:**

1. Set `TROLLEY_TASK 4` in **both** projects. Build and flash **both** boards.
2. Open a terminal on each board if you have two adapters. With one adapter, check
   one board first, then the other.

**What happens:** 50 times per second, the Remote reads the joysticks and works out:

- **Velocity** (`V`): how fast forward (+) or backward (−), from −1000 to +1000.
- **Turn** (`T`): how much right (+) or left (−).
- For **each wheel**: a **speed** from 0 to 1000 and a **direction** (`FWD`,
  `REV` or `STOP`).

By default, **joystick 1 forward/back sets the speed** and **joystick 2 left/right
steers**.

The Remote prints 5 lines per second:

```
#  1234 J1y  +620 J2x  -150 | V  +248 T   -36 | L FWD   212  R FWD   284 | disarmed LOW  | link 100% r0.0
```

The Trolley board prints the same command after it has received and checked it:

```
#  1234 V  +248 T   -36 | L FWD   212  R FWD   284 | disarmed LOW  | would drive M1    +0 M2    +0
```

`L` is the left wheel, `R` is the right wheel. "would drive" shows what the motors
would get in Task 5.

**The two buttons:**

- **Joystick 1 button = ARM / DISARM.** Let go of both sticks first, then press
  it. The text changes from `disarmed` to `ARMED`. Press again to disarm.
- **Joystick 2 button = gear.** `LOW` gear = up to 40 % speed. `HIGH` gear = up to
  100 %.

**Pass if:**

- [ ] For the same number after `#`, the values on the Remote and on the Trolley
      board are **exactly the same**.
- [ ] Stick released → both wheels `STOP 0`.
- [ ] Joystick 1 forward → both wheels `FWD`. Backward → both wheels `REV`.
- [ ] Joystick 2 right → the left wheel is faster than the right wheel.
- [ ] Pressing joystick 1 button with the sticks released shows `ARMED`. Then the
      "would drive" values follow the sticks.
- [ ] Pressing joystick 1 button while holding a stick prints
      `NOT armed: release both sticks first`.
- [ ] Joystick 2 button switches `LOW` / `HIGH`.
- [ ] The Trolley board shows `[stats] rx 50/s ... bad 0` every second.
- [ ] Switch the Remote off: within 0.3 seconds the Trolley board prints
      `>>> LINK LOST`.

---

## Task 5 — The complete trolley

**Goal:** Drive the trolley with the joysticks, by radio. Check that it is safe
and that the radio is reliable.

**Boards:** Remote = Task 5, Trolley board = Task 5.

> ⚠️ **The first time, keep the wheels off the ground.** Put the trolley on the
> floor only when everything below works.

**Steps:**

1. Set `TROLLEY_TASK 5` in **both** projects. Build and flash **both** boards.
2. Switch on both boards and the motor battery.
3. Both LEDs blink slowly. This means: radio link OK, but **disarmed**.
4. Let go of both sticks. Press the **joystick 1 button**. Both LEDs now stay
   **on**: the trolley is **ARMED** and follows the sticks.
5. Drive gently. Use the **joystick 2 button** to switch between low gear (40 %)
   and high gear (100 %).
6. Press the joystick 1 button again to disarm.

**What the LEDs mean:**

| LED | Remote | Trolley board |
|-----|--------|---------------|
| On all the time | Armed, link OK | Driving |
| Slow blink (once per second) | Disarmed, link OK | Disarmed, or waiting for you to release the sticks |
| Fast blink | No radio link | No radio link — motors stopped |
| Short flash every 2 seconds | — | Emergency stop (KEY button) is on |

**How the trolley protects itself:**

- It only moves when the Remote is **armed**. You can only arm it with the sticks
  released.
- Speed changes are smooth: 0 to full speed takes about 1.25 seconds, and stopping
  takes about 0.5 seconds.
- Before changing direction, a wheel always stops and waits half a second.
- **Failsafe:** if the Trolley board gets no command for 0.3 seconds (Remote off,
  too far away, flat battery), the motors stop.
- If the Remote loses the link for more than 1 second, it **disarms itself**. You
  have to arm it again.
- After the link comes back, the trolley waits until you **release the sticks**
  before it moves again.
- The **KEY** button on the Trolley board is an **emergency stop**. Press it once
  to stop the motors at once; press it again to release.

**Pass if (do every test):**

- [ ] Arm with the sticks released → the trolley follows the sticks.
- [ ] Forward, backward, left and right all go the correct way.
- [ ] Switch the Remote **off** while driving → within 0.3 seconds the wheels stop.
      The Trolley board prints `DRIVING -> NO LINK (failsafe)` and its LED blinks
      fast.
- [ ] Switch the Remote **on** again → the trolley does **not** move until you arm
      it again.
- [ ] Press the **KEY** button while driving → the motors stop at once. Press it
      again → you can drive again after releasing the sticks.
- [ ] Drive full speed forward, then pull the stick fully back → the wheels slow
      down, stop, wait, then go backward.
- [ ] During a 5-minute drive, the Trolley board shows `bad 0`, `failsafes 0` and
      `radio restarts 0` (or very few).

Once per second the Trolley board prints:

```
[trolley] DRIVING | rx 50/s lost 0 bad 0 | L +400 (160 rpm) R +380 (152 rpm) | EL RUN/RUN | failsafes 0 radio restarts 0
```

**Write down for the report:** results of each test above, and the `lost`,
`failsafes` and `radio restarts` numbers after the test drive.

**If the trolley does the wrong thing:**

- Spins in place when you push forward → one wheel is reversed. Change
  `MOTOR1_DIR_INVERT` or `MOTOR2_DIR_INVERT` (see Task 3).
- Turns left when you push right → in `Trolley_Receiver/Core/Inc/board_config.h`
  change `MOTOR_LEFT_DRIVER` from `1` to `2`.
- Moves slowly when nobody touches the sticks → increase `JOY_DEADZONE` in
  `Trolley_Transmitter/Core/Inc/board_config.h`, or do Task 1 again.

---

## 14. Settings you may need to change

After changing a setting, build and flash the board again.

| I want to… | File | Setting |
|------------|------|---------|
| Run another task | `<project>/Core/Inc/app_config.h` | `TROLLEY_TASK` |
| Make the trolley slower overall | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_MAX_SPEED_PERCENT` (default 100) |
| Make starting gentler | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_ACCEL_PER_S` (smaller = gentler, default 800) |
| Make stopping gentler | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_DECEL_PER_S` (smaller = gentler, default 2000) |
| Change the gear speeds | `Trolley_Transmitter/Core/Inc/app_config.h` | `GEAR_LOW_PERCENT` (40), `GEAR_HIGH_PERCENT` (100) |
| Make steering softer or stronger | `Trolley_Transmitter/Core/Inc/app_config.h` | `STEERING_PERCENT` (default 60) |
| Use a different joystick layout | `Trolley_Transmitter/Core/Inc/app_config.h` | `DRIVE_MODE` (see below) |
| Fix a joystick direction | `Trolley_Transmitter/Core/Inc/board_config.h` | `JOY1_X_INVERT` … `JOY2_Y_INVERT` |
| Fix a wheel direction | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR1_DIR_INVERT`, `MOTOR2_DIR_INVERT` |
| Swap left and right wheel | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR_LEFT_DRIVER` |
| Change the radio channel | `Common/Inc/radio_config.h` | `RADIO_CHANNEL` — **flash both boards** |
| Change the radio power | `Common/Inc/radio_config.h` | `RADIO_PA_LEVEL_DBM` — **flash both boards** |

**Joystick layouts (`DRIVE_MODE`):**

- `DRIVE_MODE_ARCADE_TWO_STICKS` (default): joystick 1 forward/back = speed,
  joystick 2 left/right = steering.
- `DRIVE_MODE_ARCADE_ONE_STICK`: joystick 1 does both.
- `DRIVE_MODE_TANK`: joystick 1 forward/back = left wheel, joystick 2
  forward/back = right wheel.

> The radio settings in `Common/Inc/radio_config.h` are used by **both** boards.
> If you change them, you must flash **both** boards, or they cannot talk.

---

## 15. When something does not work

| Problem | What to do |
|---------|------------|
| No text in the terminal | Swap the adapter's RX and TX wires. Check that GND is connected. Check the baud rate is 115200. Remote: PA9/PA10. Trolley board: PA2/PA3. |
| LED blinks very fast (5 times per second) right after start, and no text | The board could not start its crystal (clock). Check that it is a 25 MHz Black Pill. |
| `[nRF24] NOT DETECTED ... MISO is always high` | Check the MI wire and the power (5V and GND) of the radio adapter. |
| `[nRF24] NOT DETECTED ... MISO is always low` | Check the MI wire, the CSN wire and that the radio module has power. |
| `[nRF24] NOT DETECTED ... Data is garbled` | Check SCK, MO and CSN. Use shorter wires. If it still fails, set `NRF_SPI_HALF_PERIOD_NS 1000` in `board_config.h`. |
| `Settings did not stick ... not an nRF24L01+` | The radio module is an older or copy model. Set `RADIO_DATA_RATE_KBPS 1000` in `Common/Inc/radio_config.h` and flash both boards. |
| Remote says `no-ack`, Trolley board shows nothing | Both boards must run the same task. Flash both boards again (so the radio settings match). If they are very close together, move them more than 1 metre apart, or set `RADIO_PA_LEVEL_DBM -12`. |
| Trolley board: `radio restarts` goes up when the motors start | The motors pull the power down and reset the radio. Add a 100 µF capacitor on the radio adapter's VCC/GND. Keep the motor wires away from the radio wires. |
| Task 3: shows `EL RUN` and speed, but the motor does not turn | Check that the driver GND is connected to the board GND. Check the VR wire (PA9 for driver 1, PA8 for driver 2). Try `MOTOR_EL_RUN_LEVEL 0`. |
| The motors never reach full speed | The driver may need a 5 V speed signal; the board gives 3.3 V. Ask the project owner; the fix is described in the comments of `Trolley_Receiver/Core/Inc/board_config.h` section 5 and needs a small change in `Trolley_Receiver.ioc` plus a 1 kΩ resistor to 5 V on each VR wire. |
| RPM always shows 0 | Check the Signal wire. For driver 1 (PB2), add a 4.7 kΩ resistor from PB2 to 3V3. |
| The build stops with an `#error` message | Read the message. It tells you which setting is wrong and what values are allowed. |

---

## 16. Where everything is (folder map)

```
Trolley/
├── README.md                     this guide
├── Common/                       code used by BOTH boards
│   ├── Inc/radio_config.h        radio channel, speed, power, address
│   ├── Inc/trolley_protocol.h    what is inside each radio message
│   ├── Src/nrf24.c               radio module driver
│   ├── Src/trolley_protocol.c    packs and checks the radio messages
│   ├── Src/console.c             text messages on the serial port
│   └── Src/board_led.c           status LED
├── Trolley_Transmitter/          THE REMOTE
│   ├── Core/Inc/app_config.h     task number, joystick layout, gears
│   ├── Core/Inc/board_config.h   pins, joystick calibration
│   ├── Core/Src/task0_validation.c     Task 0
│   ├── Core/Src/task1_joystick.c       Task 1
│   ├── Core/Src/task2_nrf_link.c       Task 2
│   ├── Core/Src/task4_joystick_nrf.c   Task 4
│   ├── Core/Src/task5_remote.c         Task 5
│   ├── Core/Src/joystick.c       reads the joysticks
│   ├── Core/Src/remote.c         turns joystick positions into commands
│   └── Trolley_Transmitter.ioc   CubeMX settings (joystick inputs, serial port)
├── Trolley_Receiver/             THE TROLLEY BOARD
│   ├── Core/Inc/app_config.h     task number, speed limits, smoothness
│   ├── Core/Inc/board_config.h   pins, motor directions
│   ├── Core/Src/task0_validation.c     Task 0
│   ├── Core/Src/task2_nrf_link.c       Task 2
│   ├── Core/Src/task3_motor_test.c     Task 3
│   ├── Core/Src/task4_command_rx.c     Task 4
│   ├── Core/Src/task5_trolley.c        Task 5
│   ├── Core/Src/motor.c          controls the two motor drivers
│   ├── Core/Src/command_rx.c     receives and checks the commands
│   └── Trolley_Receiver.ioc      CubeMX settings (motor speed outputs, serial port)
└── tools/compile_check.sh        builds all tasks without STM32CubeIDE (for developers)
```

Each `taskN_...c` file only becomes part of the program when `TROLLEY_TASK` is set
to N. So only one task program is inside the board at a time.

---

## 17. Rules for changing the code

These are the same rules as for the whole repository (see [AGENTS.md](../AGENTS.md)):

1. **Pins are only written in `board_config.h`.** Never type a pin name like
   `GPIOB` or `GPIO_PIN_9` in any other file.
2. **Simple pins** (LED, buttons, radio, EL, Z/F, Signal) are not in the `.ioc`
   file. Only the joystick inputs, the motor speed outputs (VR) and the serial
   ports are in the `.ioc`.
3. In the files that CubeMX creates (`main.c`, `stm32f4xx_it.c`,
   `stm32f4xx_hal_msp.c`), only write code between
   `/* USER CODE BEGIN ... */` and `/* USER CODE END ... */`. Code anywhere else
   is deleted when CubeMX regenerates the files.
4. Code that both boards need goes in the `Common` folder.
5. When you move a wire, update the tables in [section 7](#7-wiring) of this
   README in the same commit.
6. To check that everything still builds without opening STM32CubeIDE, run
   `Trolley/tools/compile_check.sh` (needs `arm-none-eabi-gcc`). This only checks
   that the code builds; always test on the real boards too.
