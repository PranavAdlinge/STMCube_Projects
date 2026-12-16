# Trolley — Hand-over Guide

This guide explains how to set up, test and drive the radio-controlled trolley.
You do not need to be a programmer. If you know what a microcontroller, a motor
and a battery are, you can follow it. Every step is written out.

**How to use this guide:** read sections 1 to 7 once. Then do the tasks
(sections 8 to 13) one by one, in order. Each task tells you what to do and how
to know if it worked.

---

## Contents

1. [How the trolley works (the big picture)](#1-how-the-trolley-works-the-big-picture)
2. [The task order](#2-the-task-order)
3. [What you need](#3-what-you-need)
4. [Words used in this guide](#4-words-used-in-this-guide)
5. [Open the projects in STM32CubeIDE (one time only)](#5-open-the-projects-in-stm32cubeide-one-time-only)
6. [How to put a task program on a board](#6-how-to-put-a-task-program-on-a-board)
7. [How to read the messages from a board](#7-how-to-read-the-messages-from-a-board)
8. [Wiring](#8-wiring)
9. [Task 0 — Check the boards](#9-task-0--check-the-boards)
10. [Task 1 — Joysticks](#10-task-1--joysticks)
11. [Task 2 — Radio link](#11-task-2--radio-link)
12. [Task 3 — Motors](#12-task-3--motors)
13. [Task 4 — Joystick commands over the radio](#13-task-4--joystick-commands-over-the-radio)
14. [Task 5 — The complete trolley](#14-task-5--the-complete-trolley)
15. [Settings you may want to change](#15-settings-you-may-want-to-change)
16. [When something does not work](#16-when-something-does-not-work)
17. [Where everything is (folder map)](#17-where-everything-is-folder-map)
18. [Rules for changing the code](#18-rules-for-changing-the-code)

---

## 1. How the trolley works (the big picture)

### 1.1 The parts

```
   YOU                                            THE TROLLEY
 ┌────────────────────┐    radio     ┌────────────────────────┐   wires   ┌─────────────────┐
 │  REMOTE            │  ~~~~~~~~>   │  TROLLEY BOARD         │ ────────> │ Motor driver 1  │──> left wheel motor
 │  2 joysticks       │  50 times    │  receives the command, │           ├─────────────────┤
 │  Black Pill board  │  per second  │  controls the motors   │ ────────> │ Motor driver 2  │──> right wheel motor
 │  radio module      │              │  Black Pill board      │           └─────────────────┘
 └────────────────────┘              │  radio module          │
  project:                           └────────────────────────┘
  Trolley_Transmitter                  project: Trolley_Receiver
```

- **The Remote** is in your hand. It reads the two joysticks, works out how
  fast each wheel should turn, and sends that by radio. Its code is the project
  **`Trolley_Transmitter`**.
- **The Trolley board** sits on the trolley. It receives the radio message and
  tells the two motor drivers what to do. Its code is the project
  **`Trolley_Receiver`**.
- **The motor drivers** (model JYQD_V7.3E2) are the power boards between the
  battery and the motors. The Trolley board gives each driver four small signals:
  on/off, direction, speed, and it reads back a speed signal.
- **The motors** are two Robokits RKI-9013 hub motors: the motor is inside the
  wheel (10 inch wheel, 36 V, 350 W each, with hall sensors).

Both boards are the same type: **STM32F401CCU6 "Black Pill"**.

### 1.2 How the trolley steers

The trolley has **only two motors and two motor wheels**, one on the left and one
on the right. At the **front** are **swivel wheels** (like the wheels of an office
chair). They have no motor. They just turn and follow.

```
                FRONT
         (o)             (o)      <- swivel wheels: no motor, they follow
          │               │
          │               │
          │    trolley    │
          │               │
       [LEFT]═════════════[RIGHT] <- the two motor wheels
     driver 1           driver 2
                BACK
```

There is no steering wheel. **The trolley turns by running the two motor wheels
at different speeds.** (This is called *differential drive*. Wheelchairs and
many robots work the same way.)

- Both wheels same speed, same direction → the trolley goes **straight**.
- Left wheel faster than right → the trolley curves to the **right**.
- Right wheel faster than left → the trolley curves to the **left**.
- One wheel forward, the other backward → the trolley **turns on the spot**.

With the normal settings, the joysticks work like this (in **high gear**; in low
gear every speed is 40 % of this):

| Joystick 1 (speed) | Joystick 2 (steering) | Left wheel | Right wheel | What the trolley does |
|--------------------|-----------------------|------------|-------------|-----------------------|
| released | released | stop | stop | stands still |
| fully forward | released | 100 % forward | 100 % forward | drives straight forward |
| fully back | released | 100 % backward | 100 % backward | drives straight backward |
| fully forward | fully right | 100 % forward | 25 % forward | curves to the right |
| a little forward | fully right | forward | slows down to 0 (never backward) | tight right turn around the right wheel |
| **released** | fully right | 60 % forward | 60 % **backward** | **turns on the spot**, clockwise |
| fully back | fully right | 100 % backward | 25 % backward | reverses with the **back** swinging to the right, like a car |

Two rules you should know:

1. **The trolley only turns on the spot when the speed stick (joystick 1) is
   released.** While it drives, the inside wheel only slows down. It never runs
   backwards. This keeps turns smooth.
2. **Reversing steers like a car.** When you drive backward and push the
   steering stick right, the back of the trolley goes to the right.

You can change both rules, and the steering strength, in the settings
([section 15](#15-settings-you-may-want-to-change)).

### 1.3 Safety built into the code

- The trolley only moves when the Remote is **armed** (switched to "drive"). You
  arm it with a button, and only with both sticks released.
- If the radio signal is lost for 0.3 seconds, the trolley **stops by itself**.
- Speed changes are smooth. A wheel never jumps straight from forward to
  backward: it slows to 0, waits until the wheel has stopped turning (at least
  3 seconds), then turns the other way.
- The **KEY** button on the Trolley board is an **emergency stop**.

Details are in [Task 5](#14-task-5--the-complete-trolley).

---

## 2. The task order

The work is split into **6 tasks: Task 0 to Task 5**. Each task is a small
program that tests one part. Do them **in this order**. Do not start the next
task until the current one passes.

| Order | Task | What it tests | Program on the Remote | Program on the Trolley board |
|:-----:|------|---------------|:---------------------:|:----------------------------:|
| 1st | **Task 0** – Check the boards | The board works, the LED blinks, messages come out | Task 0 | Task 0 |
| 2nd | **Task 1** – Joysticks | The joysticks give correct numbers | Task 1 | *(not used)* |
| 3rd | **Task 2** – Radio link | The two radio modules can talk to each other | Task 2 | Task 2 |
| 4th | **Task 3** – Motors | The motor drivers start, stop, change speed and turn both ways | *(not used)* | Task 3 |
| 5th | **Task 4** – Joystick commands over the radio | Joystick moves are sent by radio and read correctly. **Motors stay off.** | Task 4 | Task 4 |
| 6th | **Task 5** – The complete trolley | You drive the trolley with the joysticks | Task 5 | Task 5 |

**Important:**

- **The task is chosen in one place, for both boards:** the file
  `Trolley/Common/Inc/select_task.h` (see [section 6](#6-how-to-put-a-task-program-on-a-board)).
- Task 1 only uses the Remote. Task 3 only uses the Trolley board. The board
  that is not used only flashes its LED briefly every 2 seconds; you can leave
  it switched off.
- When you download the code, the task is set to **Task 0**. Start there.

### Test progress (update this table after each task)

| Task | Result | Date | Notes |
|:----:|--------|------|-------|
| 0 | ✅ **Passed** on both boards | 2026-12-16 | |
| 1 | ✅ **Passed** | 2026-12-16 | Joysticks read correctly. **Not yet sure which way X and Y point** once the joysticks are fitted in the remote's case — see the note below. |
| 2 | ✅ **Passed** | 2026-12-16 | `rx 20/s`, `bad 0`; 1 lost out of about 2780 (99 % delivered) at short range. `strong` showed 0 (signal-strength indicator only; the link itself is fine). Maximum range not recorded yet. |
| 3 | ✅ **Passed** | 2026-12-16 | Both motors start / stop, change speed and direction. Motor wires on both drivers: MA/Ha blue, MB/Hb green, MC/Hc yellow (`MOTOR1_DIR_INVERT` 1, `MOTOR2_DIR_INVERT` 0). Automatic-test table and pulses per wheel turn not recorded yet. In the Arduino Serial Monitor, type the key in the message box and press Enter. |
| 4 | ✅ **Passed** | 2026-12-16 | |
| 5 | ✅ **Passed with one motor** | 2026-12-16 | Tested with **only motor driver 1 (left wheel, Signal on PB2)**; driver 2 and the right wheel are not fitted yet. **Still to do:** fit heatsinks, run Task 3 for driver 2, then Task 5 again with both motors on the floor. |

> **Joystick orientation — check after fitting the joysticks in the remote case.**
> A joystick that is mounted turned by 90° swaps its X and Y; one turned by
> 180° reverses both directions. After fitting them, run **Task 1** again and check:
>
> 1. Push each stick **forward**: the **Y** value (`n`) of that joystick must go
>    to **+1000**. Push it **right**: its **X** value must go to **+1000**.
> 2. **Forward moves X instead of Y?** In
>    `Trolley_Transmitter/Core/Inc/board_config.h`, section 5, swap the two
>    `ADC_CHANNEL_...` values of that joystick (for example `JOY1_X_ADC_CHANNEL`
>    and `JOY1_Y_ADC_CHANNEL`). No rewiring is needed.
> 3. **A direction has the wrong sign?** Set its `JOYn_X_INVERT` / `JOYn_Y_INVERT`
>    to `1` (section 6).
> 4. Then do the calibration again (`c` a few times, then `p`) and paste the new
>    block into section 6, because the min / max / centre values belong to the
>    axes.

---

## 3. What you need

- The two Black Pill boards, already wired (see [Wiring](#8-wiring)).
- A computer with **STM32CubeIDE** (version 1.13 or newer). This is the free
  program from ST used to build the code and load it into the boards.
- An **ST-Link V2** programmer (a small USB stick with 4 wires), *or* a USB-C
  cable (see [section 6](#6-how-to-put-a-task-program-on-a-board)).
- A **USB-to-serial adapter** that works with 3.3 V (for example CP2102, CH340 or
  FT232). The boards send text messages through it. One adapter is enough; you
  can move it from one board to the other.
- A **terminal program** on the computer to show those messages, for example
  PuTTY, Tera Term, or the Arduino Serial Monitor.
- A **multimeter**.
- Something to **lift the trolley** so the wheels do not touch the ground during
  the motor tests (for example a box or bricks under the frame).
- The motor battery for the trolley.

---

## 4. Words used in this guide

| Word | Meaning |
|------|---------|
| **Remote** | The hand-held board with the joysticks. Project `Trolley_Transmitter`. |
| **Trolley board** | The board on the trolley that controls the motors. Project `Trolley_Receiver`. |
| **Black Pill** | The small blue microcontroller board used for both the Remote and the Trolley board. |
| **Pin names (PA5, PB10 …)** | Each pin of the Black Pill has a name printed next to it: a letter group (A, B, C) and a number. **PA5** = group A, pin 5. |
| **Build** | Turn the code into a program the board can run. |
| **Flash** | Copy the built program into a board. |
| **Terminal** | A program on the computer that shows the text a board sends. You can also type keys in it to give the board commands. |
| **Task program** | The program for one task. You choose it with one number in the file `select_task.h`. |
| **Motor driver** | The power board (JYQD_V7.3E2) that runs one wheel motor. There are two: driver 1 (left wheel) and driver 2 (right wheel). |
| **EL** | A wire to the motor driver: motor **on (RUN)** or **off (STOP)**. |
| **Z/F** | A wire to the motor driver: **direction**, forward or reverse. |
| **VR** | A wire to the motor driver: **speed**. The board sends a fast on/off signal (PWM); the longer it is "on", the faster the motor. |
| **Signal** | A wire from the motor driver: it gives a pulse each time the motor turns a little, so the board can measure the speed. |
| **RPM** | Revolutions per minute: how many full turns the wheel makes in one minute. |
| **Swivel wheel** | A front wheel without a motor that turns freely, like on an office chair. |
| **Armed** | The trolley is allowed to move. |
| **Disarmed** | The trolley is not allowed to move. The motors stay off. |
| **Failsafe** | If the radio signal is lost, the trolley stops by itself. |
| **Gear** | A speed limit you switch with a button: **LOW** = up to 40 %, **HIGH** = up to 100 %. |
| **‰ (per mille)** | Parts of a thousand. The boards print speeds this way: 1000 ‰ = 100 %, 500 ‰ = 50 %, 300 ‰ = 30 %. |
| **Setting** | A line like `#define TROLLEY_TASK 0` in a `.h` file. You change the number, then build and flash again. |

---

## 5. Open the projects in STM32CubeIDE (one time only)

1. Get the code: `git clone https://github.com/PranavAdlinge/STMCube_Projects.git`
   (or download it as a ZIP from GitHub and unzip it).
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

**Check:** click on a project and press the **hammer** button (Build). The
window at the bottom (*Console*) should end with `0 errors`.

---

## 6. How to put a task program on a board

**The task number is in ONE file, and both boards use it.** You change one
number, then put the new program on each board.

**Step 1 — Choose the task number (one place for both boards)**

1. In STM32CubeIDE, in the *Project Explorer* on the left, open either project
   (`Trolley_Transmitter` or `Trolley_Receiver`), then the folder
   **`Common` → `Inc`**, and double-click **`select_task.h`**.
   (It is the same file in both projects: `Trolley/Common/Inc/select_task.h`.)
2. Find this line and change the number to the task you want (0 to 5):

   ```c
   #define TROLLEY_TASK        0       /* <<< 0, 1, 2, 3, 4 or 5 */
   ```

   For example, for Task 2 write `2`.
3. Save the file (**Ctrl+S**).

The file also has a small table that says what each board does in each task.
If you type a number that is not 0 to 5, the build stops with a clear message.

Now do Step 2 and Step 3 **for each board** (first the Remote, then the
Trolley board). In Task 1 and Task 3 you may skip the board that is not used.

**Step 2 — Build**

Click the project, then click the **hammer** button. Wait for `0 errors`.

**Step 3 — Flash the board**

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

## 7. How to read the messages from a board

Each board sends text messages that tell you what it is doing. You read them with
the USB-to-serial adapter and a terminal program. **In every task, the messages
are how you check the result.**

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

It shows which board it is and which task is running. In every task, press
**`h`** in the terminal to see the list of keys you can use.

---

## 8. Wiring

**Rule 1: connect all GND (ground, minus) wires together.** That means the Black
Pill GND, the GND of both motor drivers, and the minus (−) of the motor battery.
If they are not connected, the motors will not work correctly.

### 8.1 The Remote (`Trolley_Transmitter`)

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

### 8.2 The Trolley board (`Trolley_Receiver`)

| What | Wire on the part | Pin on the Black Pill |
|------|------------------|-----------------------|
| Motor driver 1 (**left** wheel) — on/off | EL | **PA5** |
| Motor driver 1 (**left** wheel) — direction | Z/F | **PB10** |
| Motor driver 1 (**left** wheel) — speed pulses | Signal | **PB2** |
| Motor driver 1 (**left** wheel) — speed | VR | **PA9** |
| Motor driver 2 (**right** wheel) — on/off | EL | **PA6** |
| Motor driver 2 (**right** wheel) — direction | Z/F | **PB1** |
| Motor driver 2 (**right** wheel) — speed pulses | Signal | **PB0** |
| Motor driver 2 (**right** wheel) — speed | VR | **PA8** |
| Both motor drivers | GND | GND |
| Radio module CE / CSN / SCK / MOSI / MISO | CE / CSN / SCK / MO / MI | **PB9 / PB8 / PB7 / PB6 / PB5** |
| Radio module power | VCC / GND | **5V** / GND |
| Serial adapter | RX / TX | **PA2** / **PA3** |
| Emergency stop button | — | PA0 (the **KEY** button on the board) |
| Status light | — | PC13 (the LED on the board) |

**Pads on each motor driver (JYQD_V7.3E2)**, read from left to right with the
three big capacitors at the top:

| Pad group | Pads, left to right | Connect to |
|-----------|---------------------|------------|
| Control (small, bottom right, marked "set") | GND, VR, Z/F, Signal, EL, 5V | GND, VR, Z/F, Signal and EL as in the table above. **Leave 5V free.** |
| Hall (small, bottom left) | GND, Hc, Hb, Ha, 5V | Thin motor wires: GND black, Hc **yellow**, Hb **green**, Ha **blue**, 5V red |
| Power and motor (big, top) | P+, P−, MC, MB, MA | P+ / P− = motor battery + / −. Thick motor wires: MC **yellow**, MB **green**, MA **blue** |

Both drivers are wired the same way. Blue and yellow are swapped on **both** the
thick and the thin wires (compared with "yellow = A"). The motor runs just as
smoothly, only in the other direction. The code takes care of this with
`MOTOR1_DIR_INVERT` / `MOTOR2_DIR_INVERT` in `board_config.h`. If you ever change
the thick wires, change the thin hall wires in the same way, or the motor will
shake and get hot.

**Left and right** are seen when you stand behind the trolley and look towards
the front (the swivel wheels). If the wheels are wired the other way round, you
do not need to move wires: change one setting (see
[Task 5](#14-task-5--the-complete-trolley)).

### 8.3 Safety checks before you power the motors

1. **Measure the Signal pins.** Turn a motor slowly by hand and measure the
   voltage on the Signal wire of the driver with a multimeter. If it goes **above
   3.3 V** (for example 5 V), add two resistors on each Signal wire before
   connecting it to the board: 10 kΩ in series, and 20 kΩ from the board pin to
   GND. (Too much voltage can damage the board pin.)
2. **PB2 pull-up.** If driver 1 never shows any speed pulses in Task 3, add a
   4.7 kΩ resistor from PB2 to 3V3. (PB2 has a resistor to GND on the Black Pill.)
3. **Extra stop safety (recommended).** The motor driver turns ON when its EL wire
   is not connected to anything. The code switches EL to STOP as soon as the board
   starts. To keep the motors stopped even while the board is being flashed, add a
   10 kΩ resistor from each EL pin (PA5 and PA6) to GND.
4. **Battery voltage.** The driver is rated for **15 to 36 V**. Measure the motor
   battery when it is **fully charged**: it must not be above 36 V. Careful: a
   "36 V" lithium battery (10 cells) is about **42 V** when full, and a "36 V"
   lead-acid battery (3 × 12 V) is about 38 V. Both are above the driver rating.
   Ask the driver supplier before using such a battery.
5. **Heatsink.** Our motors are 350 W each. The driver maker allows running
   without a heatsink only for motors below 100 W. Task 3 (wheels in the air) uses
   little power, but fit a heatsink and give the drivers air before Task 5
   (driving on the ground).
4. **Radio power.** If the radio stops working when the motors start, add a 100 µF
   capacitor across VCC and GND of the radio adapter.

### 8.4 How to move a wire to another pin

- For **most pins** (radio, buttons, LED, EL, Z/F, Signal): open
  `Core/Inc/board_config.h` of that board. Each pin is set by two lines. For
  example `NRF_CE_PORT_LETTER B` and `NRF_CE_PIN_NUMBER 9` mean PB9. Change them,
  then build and flash.
- For **joystick X/Y pins, VR (speed) pins and serial pins**: these are set in the
  `.ioc` file (`Trolley_Transmitter.ioc` or `Trolley_Receiver.ioc`). Double-click
  it to open the chip picture (CubeMX), change the pin there, click *Generate
  Code*, then update the comment in `board_config.h` and the tables in this
  README.

---

## 9. Task 0 — Check the boards

**Goal:** Make sure both boards run, the LED works, the buttons work, and messages
come out on the terminal.

**Boards:** Remote = Task 0, Trolley board = Task 0.

**Steps:**

1. Set `TROLLEY_TASK 0` in `select_task.h`. Build and flash both boards
   ([section 6](#6-how-to-put-a-task-program-on-a-board)).
2. Connect the serial adapter to the Remote. Open the terminal. Press **NRST**.
3. Do the checks below.
4. Move the serial adapter to the Trolley board and do the checks again.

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

## 10. Task 1 — Joysticks

**Goal:** Read the joystick values and measure the **minimum, maximum, centre and
dead-zone** of each joystick.

*What is the dead-zone?* A joystick never sits at exactly the same point when you
let go. The dead-zone is a small area around the centre that counts as "not
touched", so the trolley does not creep forward when nobody touches the stick.

**Boards:** Remote = Task 1. The Trolley board is not used.

**Steps:**

1. Set `TROLLEY_TASK 1` in `select_task.h`. Build and flash the **Remote**
   (`Trolley_Transmitter`). Open the terminal on the Remote.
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
8. Build and flash again. Do the checks below.

Other keys: `r` starts the min/max measurement again, `s` pauses or restarts
the 10 lines per second (handy when you want to read or copy something).

**Pass if:**

- [ ] With the sticks released, every `n` value is `0`.
- [ ] At the end of each direction, `n` is close to `+1000` or `-1000`.
- [ ] Pushing a stick **forward** gives a **positive** `n` for Y.
- [ ] Pushing a stick **right** gives a **positive** `n` for X.
- [ ] Pressing each stick down shows `B*`.

**Fix:** if a direction gives the wrong sign (for example forward gives a negative
number), open `board_config.h`, find the matching line, for example
`JOY1_Y_INVERT`, change it from `0` to `1`, then build and flash again.

**Write down for the report:** the block printed by `p` (minimum, maximum, centre
of each axis and the dead-zone).

---

## 11. Task 2 — Radio link

**Goal:** Check that the two radio modules can send and receive data reliably.

**Boards:** Remote = Task 2, Trolley board = Task 2. Both must be on at the same
time.

**Steps:**

1. Set `TROLLEY_TASK 2` in `select_task.h`. Build and flash **both** boards.
2. Put the boards at least 1 metre apart. (Very close radios can confuse each
   other.)
3. Open the terminal on one board. You can move the adapter later to check the
   other one.

**What happens:** the Remote sends 20 numbered test messages per second. The
Trolley board receives them and checks that every message is complete and correct.
When the Trolley board receives a message, it answers "got it" automatically (an
*acknowledgement*, or *ACK*).

At the start, each board prints a table of its radio settings. The **channel**,
**data rate** and **address** must be the same on both boards.

Every second, the Remote prints:

```
[TX] seq   340 | sent 20 ok 20 (100%) no-ack  0 timeout 0 | retries avg 0.0 | total 100%
```

- `ok` = messages the Trolley board confirmed. `no-ack` = no answer came back.

Every second, the Trolley board prints:

```
[RX] rx 20/s lost 0 bad 0 strong 20 | last seq   340 ... (100% delivered)
```

- `rx` = messages received, `lost` = messages that never arrived (found from
  the missing numbers), `bad` = messages that arrived damaged, `strong` = messages
  with a strong signal.

**Pass if:**

- [ ] Both boards print `[nRF24] module found and configured`.
- [ ] The Remote shows `ok 20 (100%)` or very close.
- [ ] The Trolley board shows `rx 20/s` and `bad 0`.
- [ ] Switch the Trolley board off: the Remote shows `no-ack 20`. Switch it on
      again: the Remote goes back to `ok 20` by itself.
- [ ] Walk away with the Remote. Note the distance where `lost` starts to go up.

The LED on the Trolley board flickers fast while messages arrive.

**Write down for the report:** the success percentage at short distance, and the
distance where messages start to get lost.

---

## 12. Task 3 — Motors

**Goal:** Check that each motor driver can be turned on and off, change speed, and
change direction, and measure how fast each wheel turns.

**Boards:** Trolley board = Task 3. The Remote is not used. You control the
motors by typing keys in the terminal.

> ⚠️ **Lift the trolley so the wheels do not touch the ground.**
> In this task the speed can never go above **30 %** (about 8 km/h). This limit is
> only for Task 3 (`TASK3_MAX_PERCENT`); the trolley itself in Task 5 is not
> limited by it.
> To stop everything at once, press the **space bar** in the terminal or the
> **KEY** button on the Trolley board.

Do the test in two parts: first **without** the motor battery (Part A), to check
the board and the signals safely, then **with** the battery (Part B).

**Steps:**

1. Set `TROLLEY_TASK 3` in `select_task.h`. Build and flash the **Trolley board**
   (`Trolley_Receiver`). Open the terminal on the Trolley board.
2. Do Part A, then Part B (below the key list).

| Key | What it does |
|-----|--------------|
| `1` | Control only motor driver 1 (left wheel) |
| `2` | Control only motor driver 2 (right wheel) |
| `3` | Control both drivers (this is the default) |
| `e` | Turn ON (enable) |
| `d` | Turn OFF (disable) |
| `+` | Faster (+5 %) |
| `-` | Slower (−5 %) |
| `0` | Speed to 0 |
| `m` | Speed to the test maximum (30 %) |
| `f` | Direction forward |
| `r` | Direction reverse |
| `a` | Run the automatic test (about 40 seconds) |
| space or `x` | **STOP everything now** |
| `h` | Show the key list |

Twice per second the board prints one line with both motors (driver 1, then
driver 2):

```
*M1 EL RUN  tgt  +300 out  +300 | sig  206 Hz  164 rpm  7.7 km/h (pulses 5120)   *M2 EL RUN  tgt  +300 out  +300 | sig  203 Hz  162 rpm  7.6 km/h (pulses 5046)
```

- `*` = this motor is selected.
- `EL RUN` / `EL STOP` = the motor is on / off.
- `tgt` = the speed you asked for. `out` = the speed sent to the driver right now.
  `out` moves slowly towards `tgt`, so the motor does not jerk.
  Both are in ‰: `+300` = 30 % forward, `-300` = 30 % reverse.
- `rpm` = the measured speed of the wheel (turns per minute).
- `km/h` = the same speed as the trolley would drive on the ground (wheel
  diameter 250 mm).
- `pulses` = how many Signal pulses have been counted since the start.

### Part A — without the motor battery

The drivers have no power, so the motors cannot move. You check that the
Trolley board sends the right signals. You need the multimeter (DC volts, black
probe on the Black Pill GND).

**Before you start:** the motor battery is **disconnected**. Unplug the small
control connector ("set": GND, VR, Z/F, Signal, EL) from **both** drivers, so the
board does not feed power into a driver that is switched off. Measure on the
Black Pill pins.

| # | Do this | Expected |
|---|---------|----------|
| A1 | Power the board, press NRST | The Task 3 text with the pin list appears, then a status line twice per second with `EL STOP`, `tgt +0 out +0`, `0 rpm`. |
| A2 | Measure PA5 and PA6 (EL) | **0 V** (stop) |
| A3 | Press `e` | The terminal shows `EL RUN`. PA5 and PA6 = **3.3 V**. |
| A4 | Press `d`, then `e` again | PA5 / PA6 go to 0 V, then back to 3.3 V. |
| A5 | Measure PB10 and PB1 (Z/F) | One shows **0 V**, the other **3.3 V** (one wheel is inverted). |
| A6 | Measure PA9 and PA8 (VR), press `+` twice (10 %), then `m` (30 %) | `out` rises slowly to `+100`, then `+300`. The meter shows about **0.3 V** at 10 % and **1.0 V** at 30 %. (The meter shows the average of the 10 kHz signal: % × 3.3 V.) |
| A7 | Press `r` | `out` goes to 0, `(reversing)` shows for **3 seconds**, then `out` becomes `-300`. PB10 and PB1 have **swapped** (0 V ↔ 3.3 V). |
| A8 | Press `f` | Same again: 3 seconds wait, then `+300`, and PB10 / PB1 swap back. |
| A9 | Press space | `out` jumps to 0 at once, `EL STOP`, PA5 / PA6 = 0 V. Press `e`, `m`, then the **KEY** button: same result. |
| A10 | Touch a jumper wire with a 1 kΩ resistor from PB2 to GND, then to 3V3, a few times. Do the same on PB0. | `pulses` of M1 (PB2) and then M2 (PB0) go up. (Each touch can count several pulses; that is fine.) |
| A11 | Press `a` | The automatic test runs through all steps (wait 3 s before the reverse steps) and prints the table. All RPM are 0, because no motor is connected. |

**Part A passes** if every line shows the expected result. If a pin does not
change, check the pin in the table in [section 8.2](#82-the-trolley-board-trolley_receiver)
and the solder joints on the Black Pill.

### Part B — with the motor battery

1. Press space. **Disconnect the board's power and the motor battery.** Plug the
   control connectors back into both drivers. Check that the wheels are off the
   ground.
2. If you have not done it yet: do the safety checks in
   [section 8.3](#83-safety-checks-before-you-power-the-motors) (Signal voltage,
   battery voltage).
3. Power the board (Task 3 runs, `EL STOP`), then connect the motor battery.
   → **The wheels must not move.** If one moves, press space and disconnect the
   battery.
4. Turn one wheel **exactly one full turn by hand**. The `pulses` number should go
   up by about **75** (our motors have 25 pole pairs; the driver gives 3 pulses
   per pole pair). Do the same with the other wheel.
5. Press `1` (driver 1 only), `e`, then `+` twice (10 %). → The left wheel turns
   **smoothly and quietly**. If it shakes, buzzes or jerks, press space at once,
   disconnect the battery and check the motor wires (thick and thin, see
   [section 8.2](#82-the-trolley-board-trolley_receiver)). Press space, then do the
   same with `2` (driver 2, right wheel). Then press `3` (both).

Then do these checks in order:

1. Press `e`, then press `+` a few times. → The motors start. The RPM goes up each
   time.
2. Press `d` while the motors run. → The motors stop, even though a speed is still
   set. (This tests the on/off wire, EL.) Press `e` to start again.
3. Press `r`. → The motors slow down to 0, wait until the wheels have stopped
   turning plus 3 seconds (`(reversing)` is shown meanwhile), then run the other
   way.
4. Press `f`. Look at each wheel: it must turn the way that would move the trolley
   **forward** (towards the swivel wheels). If a wheel turns the wrong way, see
   the fix below.
5. Press space to stop. Press `a` for the automatic test. It runs the motors at
   +10, +20, +30, 0, −10, −20, −30 and 0 %, 3 seconds each, and prints a table
   at the end. (Before −10 % it first waits until the wheels have stopped, so
   that step takes a few seconds longer.)

**What speeds to expect (rough guide, wheels in the air, full battery):** the
motor seller lists 26 km/h as the top speed, about 550 rpm. The speed rises
roughly in step with the percentage:

| Speed setting | About | About |
|---------------|-------|-------|
| 10 % | 55 rpm | 2.5 km/h |
| 20 % | 110 rpm | 5 km/h |
| 30 % | 165 rpm | 8 km/h |

The exact numbers depend on the battery voltage. What matters: both motors give
similar numbers, and forward and reverse are similar.

**Pass if:**

- [ ] Part A: every signal on the board is as expected.
- [ ] One wheel turn by hand gives about 75 pulses on each motor.
- [ ] Both motors run smoothly and quietly.
- [ ] Each motor starts with `e` and stops with `d`.
- [ ] The RPM goes up when the speed goes up.
- [ ] `r` makes the motor turn the other way, after stopping first.
- [ ] With `f`, both wheels would push the trolley forward.
- [ ] The automatic test table shows: 0 RPM at 0 %, more RPM at higher speed, and
      similar numbers forward and reverse.
- [ ] Space and the KEY button stop both motors at once.

**Fixes:**

- **A wheel turns the wrong way with `f`:** open
  `Trolley_Receiver/Core/Inc/board_config.h` and change `MOTOR1_DIR_INVERT` (for
  driver 1) or `MOTOR2_DIR_INVERT` (for driver 2): `0` becomes `1`, or `1`
  becomes `0`. (The two motors face opposite ways on the trolley, so normally one
  of them is inverted. Because of the way our motor wires are connected, that is
  driver 1: `MOTOR1_DIR_INVERT` starts at `1`, `MOTOR2_DIR_INVERT` at `0`.)
  Change the setting, not the wires.
- **The motor runs when it should be off, and stops when it should run:** change
  `MOTOR_EL_RUN_LEVEL` from `1` to `0`.
- **One full wheel turn is not 75 pulses:** set `MOTOR_SIGNAL_PULSES_PER_REV` in
  `board_config.h` to the number you counted, so the RPM and km/h are correct.
- **`(reversing)` stays on for 6 seconds every time:** the board keeps seeing
  speed pulses while the wheel is still. Check the Signal wire and its GND.
- **Motor does not start, or never reaches the expected speed:** see the notes on
  EL and VR in `board_config.h`, sections 4 and 5 (the driver may need 5 V
  signals).

**Write down for the report:** the automatic test table (speed vs RPM and km/h
for both motors), and the pulse count for one wheel turn.

---

## 13. Task 4 — Joystick commands over the radio

**Goal:** The Remote turns the joystick positions into driving commands and sends
them by radio. The Trolley board receives the commands and checks them.
**The motors stay off in this task**, so you can check everything safely.

**Boards:** Remote = Task 4, Trolley board = Task 4.

**Steps:**

1. Set `TROLLEY_TASK 4` in `select_task.h`. Build and flash **both** boards.
2. Open a terminal on each board if you have two adapters. With one adapter, check
   one board first, then the other.

**What happens:** 50 times per second, the Remote reads the joysticks and works out:

- **Velocity** (`V`): how fast forward (+) or backward (−), from −1000 to +1000.
- **Turn** (`T`): how much right (+) or left (−).
- For **each wheel**: a **speed** from 0 to 1000 and a **direction** (`FWD`,
  `REV` or `STOP`). See the table in [section 1.2](#12-how-the-trolley-steers).

**Joystick 1 forward/back sets the speed. Joystick 2 left/right steers.**

The Remote prints 5 lines per second:

```
#  1234 J1y  +620 J2x  -150 | V  +248 T   -36 | L FWD   212  R FWD   284 | disarmed LOW  | link 100% r0.0
```

The Trolley board prints the same command after it has received and checked it:

```
#  1234 V  +248 T   -36 | L FWD   212  R FWD   284 | disarmed LOW  | would drive M1    +0 M2    +0
```

- `#  1234` is the message number. Use it to compare the same message on both
  boards.
- `L` is the left wheel, `R` is the right wheel.
- "would drive" shows what the motors would get in Task 5 (0 while disarmed).

**The two buttons:**

- **Joystick 1 button = ARM / DISARM.** Let go of both sticks first, then press
  it. The text changes from `disarmed` to `ARMED`. Press again to disarm.
- **Joystick 2 button = gear.** `LOW` gear = up to 40 % speed. `HIGH` gear = up to
  100 %.

**Pass if:**

- [ ] For the same message number after `#`, the values on the Remote and on the
      Trolley board are **exactly the same**.
- [ ] Both sticks released → both wheels `STOP 0`.
- [ ] Joystick 1 forward → both wheels `FWD`. Backward → both wheels `REV`.
- [ ] Joystick 1 forward + joystick 2 right → both `FWD`, the left wheel faster.
      The right wheel goes down to `STOP 0` at most, never `REV`.
- [ ] Joystick 1 released + joystick 2 right → left wheel `FWD`, right wheel
      `REV`, same speed (turn on the spot).
- [ ] Joystick 1 backward + joystick 2 right → both `REV`, the **left** wheel
      faster (the back of the trolley swings right).
- [ ] Pressing joystick 1 button with the sticks released shows `ARMED`. Then the
      "would drive" values follow the sticks.
- [ ] Pressing joystick 1 button while holding a stick prints
      `NOT armed: release both sticks first`.
- [ ] Joystick 2 button switches between `LOW` and `HIGH`.
- [ ] The Trolley board shows `[stats] rx 50/s ... bad 0` every second.
- [ ] Switch the Remote off: within 0.3 seconds the Trolley board prints
      `>>> LINK LOST`.

---

## 14. Task 5 — The complete trolley

**Goal:** Drive the trolley with the joysticks, by radio. Check that it is safe
and that the radio is reliable.

**Boards:** Remote = Task 5, Trolley board = Task 5.

> ⚠️ **The first time, keep the wheels off the ground.** Put the trolley on the
> floor only when everything below works. Then start in **LOW** gear, in an open
> space.

**Steps:**

1. Set `TROLLEY_TASK 5` in `select_task.h`. Build and flash **both** boards.
2. Switch on both boards and the motor battery.
3. Both LEDs blink slowly. This means: radio link OK, but **disarmed**.
4. Let go of both sticks. Press the **joystick 1 button**. Both LEDs now stay
   **on**: the trolley is **ARMED** and follows the sticks.
5. Drive gently. Use the **joystick 2 button** to switch between low gear (40 %)
   and high gear (100 %).
6. Press the joystick 1 button again to disarm.

**How to drive:**

- **Joystick 1** forward/back = go forward/backward. Further = faster.
- **Joystick 2** left/right = steer.
- To **turn on the spot**: release joystick 1, then push joystick 2 left or right.
- When **reversing**, steer like a car: stick right = the back goes right.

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
  from full speed takes about 0.5 seconds.
- Before a wheel changes direction, it slows to 0 and waits until the wheel has
  really stopped: 3 seconds at speed 0 with no speed pulses (at most 6 seconds,
  for example on a slope). The hub motors are heavy and keep rolling, and reversing
  a spinning motor can damage the driver.
- **Failsafe:** if the Trolley board gets no command for 0.3 seconds (Remote off,
  too far away, flat battery), the motors stop.
- If the Remote gets no answer from the trolley for more than 1 second, it
  **disarms itself**. You have to arm it again.
- After the link comes back, the trolley waits until you **release the sticks**
  before it moves again. The same is true after switching on.
- The **KEY** button on the Trolley board is an **emergency stop**. Press it once
  to stop the motors at once; press it again to release.

**Pass if (do every test):**

- [ ] Arm with the sticks released → the trolley follows the sticks.
- [ ] Forward and backward go straight.
- [ ] Steering right while driving forward curves right; left curves left.
- [ ] Sticks: joystick 1 released + joystick 2 right → the trolley turns on the
      spot, clockwise (seen from above). Left → anticlockwise.
- [ ] Reversing + joystick 2 right → the back of the trolley goes to the right.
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

**Write down for the report:** the result of each test above, and the `lost`,
`failsafes` and `radio restarts` numbers after the test drive.

**Testing with one motor only** (driver 2 and the right wheel not fitted yet):

- No code change is needed. The board still sends commands to driver 2; with
  nothing connected, that does no harm. The status line shows a value for `R`
  with `0 rpm`. That is normal.
- Keep the trolley **lifted** (it cannot drive straight on one wheel) and stay
  in **LOW** gear (40 %). HIGH gear spins the wheel in the air up to about 26 km/h.
- The left wheel (driver 1) must do this:

| Sticks | Left wheel |
|--------|------------|
| Joystick 1 forward | Forward, faster the further you push |
| Joystick 1 back | Backward (after stopping and waiting about 3 s if it was turning forward) |
| Joystick 1 forward + joystick 2 right | Forward, **faster** than with joystick 1 alone |
| Joystick 1 forward + joystick 2 left | Forward, **slower**, down to stop (never backward) |
| Joystick 1 released + joystick 2 right / left | Forward / backward (turning on the spot) |
| Joystick 1 back + joystick 2 right | Backward, **faster** (steering like a car) |

- All safety tests (arming, Remote off → stop within 0.3 s, no move after the
  link comes back until armed, KEY button, 5-minute radio test) work the same
  with one motor. Do them all.
- When driver 2 and the right wheel are fitted, do Task 3 for driver 2 (check its
  direction with `f`), then Task 5 again with both motors, on the floor.

**If the trolley does the wrong thing:**

| What you see | Cause | Fix |
|--------------|-------|-----|
| Turns on the spot when you push forward | One wheel runs backwards | Change `MOTOR1_DIR_INVERT` or `MOTOR2_DIR_INVERT` (see Task 3). |
| Drives backward when you push forward | Both wheels run backwards | Change **both** `MOTOR1_DIR_INVERT` and `MOTOR2_DIR_INVERT`. |
| Turns left when you push right | Left and right wheels are swapped | In `Trolley_Receiver/Core/Inc/board_config.h` change `MOTOR_LEFT_DRIVER` from `1` to `2`. |
| Moves slowly when nobody touches the sticks | Joystick centre is not exact | Increase `JOY_DEADZONE` in `Trolley_Transmitter/Core/Inc/board_config.h`, or do Task 1 again. |
| Turns are too sharp or too fast | Steering too strong | Lower `STEERING_PERCENT` (see section 15). |

---

## 15. Settings you may want to change

After changing a setting, **build and flash** that board again.

| I want to… | File | Setting (default) |
|------------|------|-------------------|
| Run another task (both boards) | `Common/Inc/select_task.h` | `TROLLEY_TASK` (0) |
| Make the trolley slower overall | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_MAX_SPEED_PERCENT` (100) |
| Make starting gentler | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_ACCEL_PER_S` (800; smaller = gentler) |
| Make stopping gentler | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_DECEL_PER_S` (2000; smaller = gentler) |
| Change the wait before a wheel changes direction | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_REVERSE_DELAY_MS` (3000), `MOTOR_REVERSE_MAX_WAIT_MS` (6000) |
| Change the Task 3 speed limit | `Trolley_Receiver/Core/Inc/app_config.h` | `TASK3_MAX_PERCENT` (30) |
| Correct the RPM / km/h shown | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR_SIGNAL_PULSES_PER_REV` (75), `WHEEL_DIAMETER_MM` (250) |
| Change the gear speeds | `Trolley_Transmitter/Core/Inc/app_config.h` | `GEAR_LOW_PERCENT` (40), `GEAR_HIGH_PERCENT` (100) |
| Make steering softer or stronger (also the speed of turning on the spot) | `Trolley_Transmitter/Core/Inc/app_config.h` | `STEERING_PERCENT` (60) |
| Choose when the trolley may turn on the spot | `Trolley_Transmitter/Core/Inc/app_config.h` | `SPIN_ON_SPOT` (`SPIN_ONLY_WHEN_STOPPED`, see below) |
| Choose how steering works when reversing | `Trolley_Transmitter/Core/Inc/app_config.h` | `REVERSE_STEERING_LIKE_CAR` (1, see below) |
| Use a different joystick layout | `Trolley_Transmitter/Core/Inc/app_config.h` | `DRIVE_MODE` (see below) |
| Fix a joystick direction | `Trolley_Transmitter/Core/Inc/board_config.h` | `JOY1_X_INVERT` … `JOY2_Y_INVERT` |
| Fix a wheel direction | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR1_DIR_INVERT` (1), `MOTOR2_DIR_INVERT` (0) |
| Swap the left and right wheel | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR_LEFT_DRIVER` (1) |
| Change the radio channel | `Common/Inc/radio_config.h` | `RADIO_CHANNEL` (76) — **flash both boards** |
| Change the radio power | `Common/Inc/radio_config.h` | `RADIO_PA_LEVEL_DBM` (0) — **flash both boards** |

**Turning on the spot (`SPIN_ON_SPOT`):**

- `SPIN_ONLY_WHEN_STOPPED` (default): turn on the spot only when joystick 1 is
  released. While driving, the inside wheel slows down to 0 at most.
- `SPIN_NEVER`: the trolley never turns on the spot. With joystick 1 released,
  steering does nothing.
- `SPIN_ANY_TIME`: a hard turn at low speed may run the inside wheel backwards.
  Because a wheel must stop completely before changing direction, this can feel
  jerky.

**Steering when reversing (`REVERSE_STEERING_LIKE_CAR`):**

- `1` (default): like a car. Stick right = the back of the trolley goes right.
- `0`: like a robot. Stick right always turns the trolley clockwise (seen from
  above), forward or backward.

**Joystick layouts (`DRIVE_MODE`):**

- `DRIVE_MODE_ARCADE_TWO_STICKS` (default): joystick 1 forward/back = speed,
  joystick 2 left/right = steering.
- `DRIVE_MODE_ARCADE_ONE_STICK`: joystick 1 does both (forward/back = speed,
  left/right = steering).
- `DRIVE_MODE_TANK`: joystick 1 forward/back = left wheel, joystick 2
  forward/back = right wheel. (`SPIN_ON_SPOT`, `REVERSE_STEERING_LIKE_CAR` and
  `STEERING_PERCENT` are not used in this mode: you control each wheel yourself.)

> The radio settings in `Common/Inc/radio_config.h` are used by **both** boards.
> If you change them, you must flash **both** boards, or they cannot talk.

---

## 16. When something does not work

| Problem | What to do |
|---------|------------|
| No text in the terminal | Swap the adapter's RX and TX wires. Check that GND is connected. Check the baud rate is 115200. Remote: PA9/PA10. Trolley board: PA2/PA3. |
| LED blinks very fast (5 times per second) right after start, and no text | The board could not start its crystal (clock). Check that it is a 25 MHz Black Pill. |
| `[nRF24] NOT DETECTED ... MISO is always high` | Check the MI wire and the power (5V and GND) of the radio adapter. |
| `[nRF24] NOT DETECTED ... MISO is always low` | Check the MI wire, the CSN wire and that the radio module has power. |
| `[nRF24] NOT DETECTED ... Data is garbled` | Check SCK, MO and CSN. Use shorter wires. If it still fails, set `NRF_SPI_HALF_PERIOD_NS 1000` in `board_config.h`. |
| `Settings did not stick ... not an nRF24L01+` | The radio module is an older or copy model. Set `RADIO_DATA_RATE_KBPS 1000` in `Common/Inc/radio_config.h` and flash both boards. |
| Remote says `no-ack`, Trolley board shows nothing | Both boards must run the same task: after changing `select_task.h`, build and flash **both** boards. This also makes the radio settings match. If they are very close together, move them more than 1 metre apart, or set `RADIO_PA_LEVEL_DBM -12`. |
| Trolley board: `radio restarts` goes up when the motors start | The motors pull the power down and reset the radio. Add a 100 µF capacitor on the radio adapter's VCC/GND. Keep the motor wires away from the radio wires. |
| Task 3: shows `EL RUN` and a speed, but the motor does not turn | Check that the driver GND is connected to the board GND. Check the VR wire (PA9 for driver 1, PA8 for driver 2). Try `MOTOR_EL_RUN_LEVEL 0`. |
| The motors never reach full speed | The driver may need a 5 V speed signal; the board gives 3.3 V. Ask the project owner. The fix is described in the comments of `Trolley_Receiver/Core/Inc/board_config.h` section 5: a small change in `Trolley_Receiver.ioc` plus a 1 kΩ resistor to 5 V on each VR wire. |
| RPM always shows 0 | Check the Signal wire. For driver 1 (PB2), add a 4.7 kΩ resistor from PB2 to 3V3. |
| Trolley pulls to one side when driving straight | The two motors are not exactly equal. Check in the Task 3 table whether one motor has a lower RPM at the same speed, and tell the project owner. |
| The build stops with an `#error` message | Read the message. It tells you which setting is wrong and what values are allowed. |

---

## 17. Where everything is (folder map)

```
Trolley/
├── README.md                     this guide
├── Common/                       code used by BOTH boards
│   ├── Inc/select_task.h         >>> THE TASK NUMBER (0..5) FOR BOTH BOARDS <<<
│   ├── Inc/radio_config.h        radio channel, speed, power, address
│   ├── Inc/trolley_protocol.h    what is inside each radio message
│   ├── Src/nrf24.c               radio module driver
│   ├── Src/trolley_protocol.c    packs and checks the radio messages
│   ├── Src/console.c             text messages on the serial port
│   └── Src/board_led.c           status LED
├── Trolley_Transmitter/          THE REMOTE
│   ├── Core/Inc/app_config.h     joystick layout, gears, steering
│   ├── Core/Inc/board_config.h   pins, joystick calibration
│   ├── Core/Src/task0_validation.c     Task 0
│   ├── Core/Src/task1_joystick.c       Task 1
│   ├── Core/Src/task2_nrf_link.c       Task 2
│   ├── Core/Src/task3_not_used.c       Task 3 (the Remote is not used)
│   ├── Core/Src/task4_joystick_nrf.c   Task 4
│   ├── Core/Src/task5_remote.c         Task 5
│   ├── Core/Src/joystick.c       reads the joysticks
│   ├── Core/Src/remote.c         turns joystick positions into wheel speeds (steering)
│   ├── Core/Src/command_tx.c     every 20 ms: joysticks -> command -> radio (Task 4, 5)
│   └── Trolley_Transmitter.ioc   CubeMX settings (joystick inputs, serial port)
├── Trolley_Receiver/             THE TROLLEY BOARD
│   ├── Core/Inc/app_config.h     speed limits, smoothness
│   ├── Core/Inc/board_config.h   pins, motor directions, left/right wheel
│   ├── Core/Src/task0_validation.c     Task 0
│   ├── Core/Src/task1_not_used.c       Task 1 (the Trolley board is not used)
│   ├── Core/Src/task2_nrf_link.c       Task 2
│   ├── Core/Src/task3_motor_test.c     Task 3
│   ├── Core/Src/task4_command_rx.c     Task 4
│   ├── Core/Src/task5_trolley.c        Task 5
│   ├── Core/Src/motor.c          controls the two motor drivers
│   ├── Core/Src/command_rx.c     receives and checks the commands (Task 4, 5)
│   └── Trolley_Receiver.ioc      CubeMX settings (motor speed outputs, serial port)
└── tools/compile_check.sh        builds all tasks without STM32CubeIDE (for developers)
```

Each `taskN_...c` file only becomes part of the program when `TROLLEY_TASK` (in
`Common/Inc/select_task.h`) is set to N. So only one task program is inside the
board at a time. `main.c` starts it by calling `Task_Init()` once and then
`Task_Loop()` again and again.

---

## 18. Rules for changing the code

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
4. Code that both boards need goes in the `Common` folder. The task number is
   only in `Common/Inc/select_task.h`; do not add a second one.
5. When you move a wire, update the tables in [section 8](#8-wiring) of this
   README in the same commit.
6. To check that everything still builds without opening STM32CubeIDE, run
   `Trolley/tools/compile_check.sh` (needs `arm-none-eabi-gcc`). This only checks
   that the code builds; always test on the real boards too.
