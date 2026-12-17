# Trolley — Full Trial Guide (branch `full-trial`)

This branch has the **final program only**, for the full trolley trial:

- the **Remote** (`Trolley_Transmitter`) drives the trolley with **one joystick**,
- the **Trolley board** (`Trolley_Receiver`) runs the two wheel motors.

Tasks 0 to 5 were done and passed on the `main` branch. That is where the test
programs are. This branch has none of them. Pins, wiring, radio settings and
motor settings are **the same as in Task 5**. Only the way you drive has
changed: one joystick does everything.

> ⚠️ Read [section 8 (cautions)](#8-cautions-before-you-connect-the-trolley)
> before you connect the motor battery.

---

## Contents

1. [How the trolley works](#1-how-the-trolley-works)
2. [Driving with one joystick](#2-driving-with-one-joystick)
3. [Arming, gear, LEDs and safety](#3-arming-gear-leds-and-safety)
4. [Put the programs on the boards](#4-put-the-programs-on-the-boards)
5. [Read the messages from a board](#5-read-the-messages-from-a-board)
6. [Wiring](#6-wiring)
7. [Power](#7-power)
8. [Cautions before you connect the trolley](#8-cautions-before-you-connect-the-trolley)
9. [Full trial, step by step](#9-full-trial-step-by-step)
10. [Test record](#10-test-record)
11. [Settings you may want to change](#11-settings-you-may-want-to-change)
12. [When something does not work](#12-when-something-does-not-work)
13. [Where everything is (folder map)](#13-where-everything-is-folder-map)
14. [Rules for changing the code](#14-rules-for-changing-the-code)

---

## 1. How the trolley works

- The trolley has **two motor wheels** (left and right, hub motors) and
  **swivel wheels at the front** that turn freely, like on an office chair.
- Each motor wheel has its own **motor driver** (JYQD_V7.3E2):
  driver 1 = **left** wheel, driver 2 = **right** wheel.
- The trolley **steers by running the two wheels at different speeds.** Right
  wheel slower → it curves right. Wheels turning opposite ways → it turns on the
  spot.
- The Remote reads the joystick 50 times per second. It works out the left and
  right wheel speeds and sends them by radio (nRF24L01).
- The Trolley board checks each radio message. It changes the wheel speeds
  smoothly and stops the motors if anything goes wrong.

**Left and right** are seen when you stand **behind** the trolley and look
towards the front (the swivel wheels).

---

## 2. Driving with one joystick

**Joystick 1** does everything:

- **forward / back** = speed (push further = faster),
- **left / right** = steering.

Think of the stick as a compass. North is forward, away from you:

```
                 N  forward
          NW            NE
   W  turn left     ●     turn right  E
     on the spot         on the spot
          SW            SE
                 S  backward
```

| Stick | Left wheel | Right wheel | What the trolley does |
|-------|-----------|-------------|-----------------------|
| **N** (forward) | forward | forward, same speed | drives straight forward |
| **NE** (forward + right) | forward, fast | forward, slow | curves to the **right** |
| **E** (fully right) | forward | backward | **turns right on the spot** (clockwise, seen from above) |
| **SE** (back + right) | backward, fast | backward, slow | reverses; the **back of the trolley swings right** (like a car) |
| **S** (back) | backward | backward, same speed | drives straight back |
| **SW** (back + left) | backward, slow | backward, fast | reverses; the back swings left |
| **W** (fully left) | backward | forward | **turns left on the spot** (anticlockwise) |
| **NW** (forward + left) | forward, slow | forward, fast | curves to the **left** |
| **centre** (let go) | stop | stop | stops (smoothly) |

The further you push towards the side, the tighter the curve. While driving,
the inside wheel slows down, at most to a stop. It never runs backwards while
you drive, because a hub motor must stop fully before it changes direction.

**Numbers.** These are the wheel speeds for the stick pushed fully, in **LOW**
gear (40 %). 1000 = full speed:

| Stick | N | NE | E | SE | S | SW | W | NW |
|-------|---|----|---|----|---|----|---|----|
| Left  | +400 | +400 | +240 | −400 | −400 | −100 | −240 | +100 |
| Right | +400 | +100 | −240 | −100 | −400 | −400 | +240 | +400 |

In **HIGH** gear (100 %) the numbers are 2.5 times bigger (N = +1000).

**How it is worked out** (in `Trolley_Transmitter/Core/Src/remote.c`):

```
throttle = stick forward/back              (-1000 .. +1000)
steer    = stick left/right × STEERING_PERCENT (60 %)
when reversing: steer is flipped           (REVERSE_STEERING_LIKE_CAR)
left  wheel = throttle + steer
right wheel = throttle − steer
while driving: the inside wheel stops at 0 (SPIN_ON_SPOT)
if a wheel goes above 1000, both are scaled down together
then the gear limit: LOW 40 %, HIGH 100 %
```

You can change how it feels in `Trolley_Transmitter/Core/Inc/app_config.h`:

| Setting | Default | What it does |
|---------|---------|--------------|
| `STEERING_PERCENT` | 60 | How strong the steering is. Lower = wider curves and slower turning on the spot. |
| `SPIN_ON_SPOT` | `SPIN_ONLY_WHEN_STOPPED` | Turning on the spot only with the stick fully left / right. `SPIN_NEVER` = never turn on the spot. `SPIN_ANY_TIME` = the inside wheel may also reverse while driving (feels jerky, because it must stop and wait 3 s first). |
| `REVERSE_STEERING_LIKE_CAR` | 1 | 1 = reversing works like a car (stick right = the back goes right). 0 = stick right always turns clockwise. |
| `GEAR_LOW_PERCENT` / `GEAR_HIGH_PERCENT` | 40 / 100 | Speed limit of each gear. LOW ≈ 10 km/h, HIGH ≈ 26 km/h. |
| `START_IN_HIGH_GEAR` | 0 | The Remote starts in LOW gear. |

---

## 3. Arming, gear, LEDs and safety

### Buttons on the Remote

| Button | What it does |
|--------|--------------|
| **Joystick 1 pressed down** | **ARM / DISARM.** Only works with the stick **let go** (in the centre). |
| **Joystick 2 button** (optional) | **Gear** LOW ↔ HIGH. If joystick 2 is not fitted, the Remote stays in LOW gear. |
| KEY on the Remote board | **Do not press.** It is wired to PA0 (joystick X) and spoils the reading. |

**Why "only with the stick let go"?** With one joystick, you press the same
stick you steer with. It is easy to press it down by accident in a sharp turn.
So:

- **To arm:** let go of the stick, then press it down. If you press while the
  stick is pushed, the Remote prints `NOT armed: let go of the stick first`.
- **To disarm:** let go of the stick (the trolley stops), then press it down.
- **While driving**, pressing the stick down does **nothing**. The Remote prints
  `button ignored while the stick is pushed`.
- **To stop quickly:** let go of the stick. In an emergency, press **KEY on the
  Trolley board** or switch off the motor battery.

### LEDs

| LED | Remote | Trolley board |
|-----|--------|---------------|
| On all the time | ARMED, link OK | DRIVING |
| Slow blink (1 per second) | disarmed, link OK | disarmed, or waiting for you to let go of the stick |
| Fast blink (5 per second) | no radio link | no radio link, motors stopped |
| Short flash every 2 s | — | LOCAL STOP is on (KEY button) |

### How the trolley protects itself

- **Starts disarmed.** Both boards start with the motors off.
- **Smooth speed.** 0 → full speed takes about 1.25 s. Full speed → stop takes
  about 0.5 s.
- **Safe direction change.** Before a wheel changes direction, it slows to 0
  and waits until the wheel has really stopped: 3 s with no speed pulses, at
  most 6 s. Reversing a spinning hub motor can damage the driver.
- **Failsafe.** No valid radio message for 0.3 s (Remote off, out of range,
  flat battery) → the motors stop.
- **Remote disarms itself** if the trolley does not answer for 1 s. You have to
  arm it again.
- **Stick check after power-up and after a failsafe.** The trolley does not move
  until it has seen the stick let go once.
- **LOCAL STOP.** The KEY button on the Trolley board switches the motors off at
  once. Press it again to release. Then let go of the stick to drive again.
- **Motors off from the start.** The first thing the Trolley board does after a
  reset is set EL = STOP and speed = 0.
- **Checked messages.** Each radio message has a check number (CRC). Broken
  messages are thrown away.

---

## 4. Put the programs on the boards

There is **one program per board**. There is no task number to choose.

| Board | Project in STM32CubeIDE | Program file |
|-------|-------------------------|--------------|
| Remote | `Trolley_Transmitter` | `Core/Src/remote_app.c` |
| Trolley board | `Trolley_Receiver` | `Core/Src/trolley_app.c` |

### First time on this branch

1. Get the branch:
   `git fetch origin full-trial` and then `git checkout full-trial`.
   (Or download the `full-trial` branch as a ZIP from GitHub.)
2. **Close STM32CubeIDE** before you switch branch. Or, after switching, click
   each project and press **F5** (Refresh).
3. If the projects are not in STM32CubeIDE yet: **File → Import… → General →
   Existing Projects into Workspace**, choose the `Trolley` folder, tick both
   projects. Do **NOT** tick "Copy projects into workspace".
4. For **each** project: **Project → Clean…**, then build (hammer button). Wait
   for `0 errors`. Cleaning removes old Task files from the last build.

### Flash a board

1. Connect the ST-Link to the board: 3.3V–3V3, SWDIO–DIO, SWCLK–CLK, GND–GND.
   (If the board already has power from somewhere else, leave the 3.3V wire
   off. See [Power](#7-power).)
2. In the *Project Explorer*, **click the right project**. Then click **Run → Run
   As → STM32 C/C++ Application**.
3. Wait for `Download verified successfully`.

> ⚠️ **Careful with the green ▶ button.** It flashes the project you flashed
> **last**, not the one you clicked. When you switch boards, use **Run → Run
> As** on the right project. The start-up text tells you which program is
> running: `Trolley - REMOTE` or `Trolley - TROLLEY BOARD`.

*Without ST-Link:* hold **BOOT0**, tap **NRST**, let go of BOOT0. Then use
STM32CubeProgrammer (USB → Connect) to download `Debug/<project>.elf`, and tap
NRST.

---

## 5. Read the messages from a board

Use the USB-to-serial adapter (3.3 V type). The board's USB-C socket does
**not** carry the messages. Connect only **3 wires**: TX goes to RX, RX goes to
TX.

| Adapter pin | Remote | Trolley board |
|-------------|--------|---------------|
| RX | **PA9** | **PA2** |
| TX | **PA10** | **PA3** |
| GND | GND | GND |

Do **not** connect the adapter's 5V or 3V3 pin.

Terminal settings: **115200** baud, 8 data bits, no parity, 1 stop bit, no flow
control.

**Arduino Serial Monitor:** type the key in the message box at the top, then
press **Enter**. (Pressing a key in the output area does nothing.)

### Keys

| Key | Remote | Trolley board |
|-----|--------|---------------|
| `h` | help | help |
| `v` | verbose: every command, 5 lines per second | verbose: target / real speed and **pulse count** of each wheel |
| `d` | radio module registers | radio module registers |
| `j` | **joystick check** on/off (the Remote stays disarmed) | — |
| `r` / `p` | in the joystick check: restart min/max / print calibration | — |
| space or `x` | — | LOCAL STOP on/off (same as the KEY button) |

### What you see

Remote, once per second:

```
[remote] ARMED    LOW  gear | link OK   100% (retries 0.0) | L FWD  400  R FWD  100
```

Trolley board, once per second:

```
[trolley] DRIVING            | rx 50/s lost 0 bad 0 | L  +400 160 rpm  7.5 km/h  R  +100  40 rpm  1.8 km/h | EL RUN/RUN | failsafes 0 radio restarts 0
```

When the Trolley board starts, it prints the driver pins and the direction
settings. Check them once:

```
Driver 1: EL PA5  Z/F PB10  Signal PB2  VR PA9 (TIM1 CH2)  (direction invert 0)
Driver 2: EL PA6  Z/F PB1  Signal PB0  VR PA8 (TIM1 CH1)  (direction invert 1)
```

---

## 6. Wiring

The pins are **the same as in Task 5**. Nothing has moved.

### 6.1 The Remote (`Trolley_Transmitter`)

| What | Wire on the part | Pin on the Black Pill |
|------|------------------|-----------------------|
| Radio CE / CSN / SCK / MOSI / MISO | CE / CSN / SCK / MO / MI | **PB9 / PB8 / PB7 / PB6 / PB5** |
| Radio power | VCC / GND | **5V** / GND (through the radio adapter board) |
| **Joystick 1** left-right | X | **PA0** |
| **Joystick 1** forward-back | Y | **PA1** |
| **Joystick 1** button (ARM / DISARM) | B / SW | **PA2** |
| Joystick 2 button (gear, optional) | B / SW | **PA5** |
| Joystick 2 X / Y | X / Y | PA3 / PA4 — **not used**; may stay connected |
| Joystick power | V / G | **3V3** / GND (**not** 5V) |
| Serial adapter | RX / TX | PA9 / PA10 |
| Status LED | — | PC13 (on the board) |

### 6.2 The Trolley board (`Trolley_Receiver`)

| What | Driver pad | Pin on the Black Pill |
|------|-----------|-----------------------|
| Driver 1 (**left** wheel) on/off | EL | **PA5** |
| Driver 1 (**left** wheel) direction | Z/F | **PB10** |
| Driver 1 (**left** wheel) speed pulses | Signal | **PB2** |
| Driver 1 (**left** wheel) speed | VR | **PA9** |
| Driver 2 (**right** wheel) on/off | EL | **PA6** |
| Driver 2 (**right** wheel) direction | Z/F | **PB1** |
| Driver 2 (**right** wheel) speed pulses | Signal | **PB0** |
| Driver 2 (**right** wheel) speed | VR | **PA8** |
| Both drivers | GND (control pad) | GND |
| Both drivers | 5V (control pad) | **leave free** |
| Radio CE / CSN / SCK / MOSI / MISO | CE / CSN / SCK / MO / MI | **PB9 / PB8 / PB7 / PB6 / PB5** |
| Radio power | VCC / GND | **5V** / GND |
| Serial adapter | RX / TX | PA2 / PA3 |
| LOCAL STOP | — | PA0 (the KEY button on the board) |
| Status LED | — | PC13 (on the board) |

> **Driver 2 is assumed on PA6 / PB1 / PB0 / PA8**, as planned from the start.
> Driver 2 was not used in the tests yet. If it is wired to other pins, change
> `MOTOR2_...` in `Trolley_Receiver/Core/Inc/board_config.h` and this table.

### 6.3 Pads on each motor driver (JYQD_V7.3E2)

Read from left to right, with the three big capacitors at the top:

| Pad group | Pads, left to right | Connect to |
|-----------|---------------------|------------|
| Control (small, marked "set") | GND, VR, Z/F, Signal, EL, 5V | GND, VR, Z/F, Signal, EL as in 6.2. **5V stays free.** |
| Hall (small) | GND, Hc, Hb, Ha, 5V | thin motor wires: GND black, Hc **yellow**, Hb **green**, Ha **blue**, 5V red |
| Power + motor (big) | P+, P−, MC, MB, MA | P+ / P− = battery + / −; thick motor wires: MC **yellow**, MB **green**, MA **blue** |

- **Wire driver 2 exactly like driver 1** (same colours on the same pads).
- The right motor is mounted mirrored. So with the same wiring it turns the
  other way, seen from the trolley. That is why the two drivers have
  different settings: `MOTOR1_DIR_INVERT 0` (left) and `MOTOR2_DIR_INVERT 1`
  (right). These values were found on the assembled trolley: with the old
  values (1 / 0) the trolley rolled **backward** on "forward" in the Task 3
  test, so both were flipped.
  **Check this with the wheels lifted** ([step 9.4](#94-wheels-lifted-direction-check)).
- If you ever swap thick motor wires, swap the **thin hall wires in the same
  way**. Otherwise the motor shakes, makes noise and gets hot.

---

## 7. Power

| Situation | Remote | Trolley board |
|-----------|--------|---------------|
| On the bench | USB-C (computer or power bank) | USB-C |
| On the trolley | USB-C power bank | **buck converter** from the motor battery → **5.0 V** into the **5V** pin, GND to GND |

- The buck converter must be rated for **more than the full battery voltage**
  (a 60 V type for a 36 V battery). **Set it to 5.0 V with a multimeter before
  you connect the board.**
- **Use one power source at a time on a board.** Do not plug in USB-C while the
  board gets 5 V from the buck converter.
- When the board has its own power, connect the ST-Link **without** its 3.3V
  wire (only SWDIO, SWCLK, GND).
- The serial adapter: only TX, RX and GND. Never its 5V or 3V3 pin.
- The drivers' **5V control pad is not connected** to the board. It cannot
  supply the board.
- **Signal pulses need the motor battery.** The hall sensors get their power
  from the driver, so with the battery off, a wheel turned by hand gives no
  pulses.

---

## 8. Cautions before you connect the trolley

Go through this list **every time** something is rewired. Tick each line.

### Battery and power wires

- [ ] **Battery voltage, fully charged: 36 V or less.** The drivers are rated
      15–36 V. A "36 V" lithium pack (10 cells) is **42 V** when full. A "36 V"
      lead-acid pack (3 × 12 V) is about 38 V. Both are **too high**. Measure
      the battery with a multimeter.
- [ ] **P+ and P− the right way round on BOTH drivers.** Check with the
      multimeter **before** switching on: red probe on P+, black probe on P−.
      It must show **+** battery voltage. Reverse polarity destroys the driver
      at once.
- [ ] **A fuse** close to the battery + (about 30 A for two 15 A drivers) and a
      **main switch**, so you can cut the power quickly.
- [ ] **Thick wires** from the battery to the drivers (2.5 mm² or more; 4 mm² for
      a shared part feeding both drivers). Tight screw terminals, no loose
      strands.
- [ ] A small **spark when the battery is connected** is normal: the big
      capacitors are charging. Use the main switch instead of plugging wires
      in and out.

### Ground and signal wires

- [ ] **All GNDs connected together:** Black Pill GND, the GND control pad of
      **both** drivers, and battery − (through the drivers' P−). Without a
      common GND the motors do strange things.
- [ ] **Driver 5V control pad left free** on both drivers.
- [ ] **Signal voltage ≤ 3.3 V.** For each driver: battery on, turn the wheel
      slowly by hand, measure Signal to GND. If it goes **above 3.3 V**, add a
      divider on that Signal wire: 10 kΩ in series, 20 kΩ from the board pin to
      GND. (Driver 1 on PB2 worked in Task 5. Measure driver 2 on PB0 too.)
- [ ] **EL pull-downs (recommended):** a 10 kΩ resistor from **PA5 to GND** and
      from **PA6 to GND**. The driver treats an **unconnected** EL as RUN. The
      resistor keeps the motors off while the board is resetting, being
      flashed or unplugged.
- [ ] **Control wires and radio wires away from the thick motor wires.** Twist
      each driver's control wires together with their GND if they are long.
- [ ] If the radio drops out when the motors start: add a **100 µF capacitor**
      across VCC/GND of the radio module, on both boards.

### Motor wires

- [ ] **Driver 2 wired exactly like driver 1:** MA blue, MB green, MC yellow;
      Ha blue, Hb green, Hc yellow.
- [ ] If thick wires are swapped, the thin **hall wires are swapped in the same
      way**.
- [ ] Wheels turn freely by hand with the battery off. Nothing rubs.

### Heat

- [ ] **Heatsink on both drivers.** Each motor is 350 W. The driver maker allows
      no heatsink only below 100 W.
- [ ] The heatsink is fixed with an **insulating** thermal pad or thermal tape
      (not bare metal on the MOSFETs).
- [ ] **Continuity check:** multimeter on beep mode, between the heatsink and
      each of P+, P−, MA, MB, MC. **It must NOT beep.** If it beeps, the
      heatsink is touching a live part: fix it before power-on.
- [ ] Air can reach the drivers. After the first drives, touch the heatsinks
      (battery off): warm is fine; too hot to hold means stop and check.

### Switch-on order and driving

- [ ] **Switch-on order:** Remote first, then the Trolley board, the **motor
      battery last.** Switch-off order: battery first.
- [ ] **Battery off before touching any wire.**
- [ ] **First run with the wheels lifted** (frame on boxes or bricks).
- [ ] Start in **LOW gear** (40 %, about 10 km/h). **HIGH gear is up to about
      26 km/h**: only in a big open space, after LOW gear works well.
- [ ] **Open space**, nobody in front of or behind the trolley. One person holds
      the Remote; another stands next to the main switch.
- [ ] Remember the **3 second wait** before a wheel changes direction. The
      trolley rolls a little before it reverses. That is normal.
- [ ] **Joystick check (`j`) after the Remote is put in its case.** The stick
      may now point another way.
- [ ] **Let go of the joystick** while switching on the Remote. It measures the
      centre at power-up.

---

## 9. Full trial, step by step

Do the steps in this order. Do not skip one.

### 9.1 Flash both boards

Flash `Trolley_Transmitter` on the Remote and `Trolley_Receiver` on the Trolley
board ([section 4](#4-put-the-programs-on-the-boards)). Check the start-up text
of each:

- Remote: `Trolley - REMOTE (Trolley_Transmitter)`, `[nRF24] OK`.
- Trolley board: `Trolley - TROLLEY BOARD (Trolley_Receiver)`, `[nRF24] OK`,
  and the driver pins as in [section 5](#5-read-the-messages-from-a-board).

### 9.2 Joystick check (Remote only, no battery needed)

1. Serial adapter on the Remote. Type `j` (+ Enter in the Arduino Serial Monitor).
2. **Stick forward:** `Y` must go to about **+1000**, and `L FWD  R FWD`.
3. **Stick right:** `X` must go to about **+1000**, and `L FWD  R REV`.
4. Let go: X and Y must show **+0**.
5. Wrong? In `Trolley_Transmitter/Core/Inc/board_config.h`:
   - Y shows − when forward → `JOY1_Y_INVERT 1`. X shows − when right →
     `JOY1_X_INVERT 1`.
   - Pushing forward changes **X** (not Y) → swap the values of
     `JOY1_X_ADC_CHANNEL` and `JOY1_Y_ADC_CHANNEL`.
   - Not +0 when let go → raise `JOY_DEADZONE` (120) a little.
   - Does not reach ±1000 at the edges → move the stick to all edges, press
     `p` and copy the printed `JOY1_...` lines into `board_config.h`.
6. Press both buttons: `btn ARM` / `GEAR` must appear.
7. Type `j` again to leave. Build and flash again if you changed anything.

### 9.3 Radio link, motors off

1. Both boards on, **motor battery off**.
2. Both LEDs blink **slowly**: link OK, disarmed.
3. Remote: `link OK 100%`. Trolley board: `rx 50/s lost 0 bad 0`.
4. Switch the Remote off: the Trolley board LED blinks fast and prints
   `NO LINK`.

### 9.4 Wheels lifted, direction check

1. **Lift the trolley** so that both wheels are off the ground.
2. Battery on. Remote in **LOW** gear. Let go of the stick, press it down →
   **ARMED**.
3. Push the stick **gently forward.** **Each wheel must turn the way that rolls
   the trolley FORWARD.**

| What you see | Fix (in `Trolley_Receiver/Core/Inc/board_config.h`) |
|--------------|------------------------------------------------------|
| Left wheel turns backward | flip `MOTOR1_DIR_INVERT` (0 → 1) |
| Right wheel turns backward | flip `MOTOR2_DIR_INVERT` (1 → 0) |
| Stick forward + right → the **left** wheel slows down (should be the right one) | `MOTOR_LEFT_DRIVER` 1 → 2 (left and right are swapped) |
| A wheel shakes, hums, or gets hot | Battery off. Phase and hall wires do not match. Check 6.3. |

4. Go through all 8 directions of [section 2](#2-driving-with-one-joystick) and
   compare the wheels with the table.
5. **Pulse check for driver 2:** disarm, type `v` on the Trolley board, turn the
   right wheel **one full turn** by hand. The `R ... pulses` number must go up
   by about **75**. (Driver 1 already passed this check.) No pulses → check the
   Signal wire on PB0 and its voltage.

### 9.5 Safety tests (wheels still lifted)

- [ ] Press the stick down **while pushing it** → `button ignored` and the wheels
      keep turning.
- [ ] Let go of the stick → the wheels slow down and stop.
- [ ] Switch the Remote **off** while the wheels turn → they stop within 0.3 s;
      the Trolley board prints `DRIVING -> NO LINK (failsafe)`.
- [ ] Switch the Remote on again → nothing moves until you arm again.
- [ ] **KEY** on the Trolley board while driving → motors off at once. KEY again
      → you can drive after letting go of the stick.
- [ ] Full forward, then full back → the wheels stop, wait about 3 s, then
      reverse.

### 9.6 On the floor

1. Battery off, put the trolley on the floor, battery on.
2. **LOW gear**, open space. Arm.
3. Drive slowly: forward, curve left and right, turn on the spot, reverse.
4. Drive 5 minutes. Then read the Trolley board: `lost`, `bad`, `failsafes`,
   `radio restarts` must stay at 0 or very low.
5. Battery off, feel the heatsinks and motor wires.
6. Only then try **HIGH** gear, in a big open space.

---

## 10. Test record

Fill in during the trial.

| # | Test | Result (pass / fail, notes) |
|---|------|-----------------------------|
| 1 | Both boards flashed, correct start-up text | |
| 2 | Joystick check: forward = Y +1000, right = X +1000, centre +0 | |
| 3 | Radio link 100 %, failsafe when Remote off | |
| 4 | Wheels lifted: both wheels forward with stick forward | |
| 5 | All 8 directions match the table | |
| 6 | Driver 2 pulse check (about 75 per turn) | |
| 7 | Button ignored while the stick is pushed | |
| 8 | Remote off → stop within 0.3 s; no move until armed again | |
| 9 | KEY = LOCAL STOP works | |
| 10 | Direction change waits about 3 s | |
| 11 | Floor: straight, curves, turn on the spot, reverse (LOW gear) | |
| 12 | 5 minutes driving: lost / bad / failsafes / radio restarts | |
| 13 | Heatsinks and wires after driving: temperature OK | |
| 14 | HIGH gear (optional) | |

Settings used: `MOTOR1_DIR_INVERT` = __ , `MOTOR2_DIR_INVERT` = __ ,
`MOTOR_LEFT_DRIVER` = __ , `JOY1_X_INVERT` = __ , `JOY1_Y_INVERT` = __ ,
`STEERING_PERCENT` = __ .

---

## 11. Settings you may want to change

After changing a setting, **build and flash that board** again.

| I want to… | File | Setting (default) |
|------------|------|-------------------|
| Make steering softer / stronger | `Trolley_Transmitter/Core/Inc/app_config.h` | `STEERING_PERCENT` (60) |
| Choose when the trolley may turn on the spot | `Trolley_Transmitter/Core/Inc/app_config.h` | `SPIN_ON_SPOT` (`SPIN_ONLY_WHEN_STOPPED`) |
| Change how reversing steers | `Trolley_Transmitter/Core/Inc/app_config.h` | `REVERSE_STEERING_LIKE_CAR` (1) |
| Change the gear speeds | `Trolley_Transmitter/Core/Inc/app_config.h` | `GEAR_LOW_PERCENT` (40), `GEAR_HIGH_PERCENT` (100) |
| Start in HIGH gear | `Trolley_Transmitter/Core/Inc/app_config.h` | `START_IN_HIGH_GEAR` (0) |
| Change when the Remote disarms on link loss | `Trolley_Transmitter/Core/Inc/app_config.h` | `DISARM_ON_LINK_LOSS_MS` (1000) |
| Fix the joystick direction | `Trolley_Transmitter/Core/Inc/board_config.h` | `JOY1_X_INVERT`, `JOY1_Y_INVERT` (0) |
| Stop slow creeping with the stick let go | `Trolley_Transmitter/Core/Inc/board_config.h` | `JOY_DEADZONE` (120) |
| Make the trolley slower overall | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_MAX_SPEED_PERCENT` (100) |
| Make starting / stopping gentler | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_ACCEL_PER_S` (800), `MOTOR_DECEL_PER_S` (2000); smaller = gentler |
| Change the wait before a wheel reverses | `Trolley_Receiver/Core/Inc/app_config.h` | `MOTOR_REVERSE_DELAY_MS` (3000), `MOTOR_REVERSE_MAX_WAIT_MS` (6000) |
| Fix a wheel direction | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR1_DIR_INVERT` (0), `MOTOR2_DIR_INVERT` (1) |
| Swap left and right wheel | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR_LEFT_DRIVER` (1) |
| Move driver 2 to other pins | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR2_EL_...`, `MOTOR2_DIR_...`, `MOTOR2_SIG_...` |
| Correct the rpm / km/h shown | `Trolley_Receiver/Core/Inc/board_config.h` | `MOTOR_SIGNAL_PULSES_PER_REV` (75), `WHEEL_DIAMETER_MM` (250) |
| Radio channel / power | `Common/Inc/radio_config.h` | `RADIO_CHANNEL` (76), `RADIO_PA_LEVEL_DBM` (0). **Flash both boards.** |

If you type a value that is not allowed, the build stops with an `#error`
message. The message says which setting is wrong and which values are allowed.

---

## 12. When something does not work

| Problem | What to do |
|---------|------------|
| Wrong program on a board (start-up text says the other board) | Flash with **Run → Run As** on the correct project, not the green ▶ ([section 4](#4-put-the-programs-on-the-boards)). |
| Build error about `task...c`, `select_task.h` or `Task_Init` | Old files from `main`. Refresh the project (F5), then **Project → Clean**. |
| No text in the terminal | Swap the adapter's RX and TX. Check GND. 115200 baud. Remote PA9/PA10, Trolley board PA2/PA3. |
| Keys do nothing | Arduino Serial Monitor: type the key in the box at the top and press Enter. Check the adapter's TX goes to the board's RX pin (Remote PA10, Trolley board PA3). |
| `NOT armed: let go of the stick first` but the stick is let go | The centre is off. Type `j`: X and Y must be +0. Raise `JOY_DEADZONE`, or power the Remote on again with the stick let go. |
| Remote arms, then disarms after 1 s | The trolley does not answer: check its radio, `link` on the Remote and `rx` on the Trolley board. |
| Trolley board stays at `release stick` | It waits for the stick to be let go once. Let go of the stick. |
| Trolley board `radio restarts` goes up when the motors start | Power dip. Add a 100 µF capacitor on the radio module, keep motor wires away from the radio. |
| `EL RUN` and a speed shown, but a motor does not turn | Driver GND connected to the board GND? VR wire on PA9 (driver 1) / PA8 (driver 2)? Battery on and above 15 V? |
| A wheel shakes, hums, or gets hot | Battery off at once. Thick and thin motor wires do not match (section 6.3). |
| Turns on the spot when you push forward | One wheel runs backward: flip its `MOTORx_DIR_INVERT`. |
| Drives backward when you push forward | Both wheels run backward: flip **both** `MOTORx_DIR_INVERT`. |
| Turns left when you push right | `MOTOR_LEFT_DRIVER` 1 → 2, or check `JOY1_X_INVERT` with `j`. |
| Pulls to one side when driving straight | Compare the `rpm` of L and R at the same speed. Tell the project owner. |
| rpm of the right wheel always 0 | Signal wire of driver 2 on PB0. Battery on. Voltage ≤ 3.3 V. |
| Never reaches full speed | The driver may need a 5 V speed signal. See section 5 of `Trolley_Receiver/Core/Inc/board_config.h`. |

---

## 13. Where everything is (folder map)

```
Trolley/
├── README.md                        this guide
├── Common/                          code used by BOTH boards
│   ├── Inc/app.h                    App_Init() / App_Loop(), called by main.c
│   ├── Inc/radio_config.h           radio channel, speed, power, timeouts
│   ├── Inc/trolley_protocol.h       what is inside a radio message
│   ├── Src/nrf24.c                  radio module driver
│   ├── Src/trolley_protocol.c       packs and checks radio messages (CRC)
│   ├── Src/console.c                text messages on the serial port
│   └── Src/board_led.c              status LED
├── Trolley_Transmitter/             THE REMOTE
│   ├── Core/Inc/app_config.h        steering, gears, safety
│   ├── Core/Inc/board_config.h      pins, joystick calibration
│   ├── Core/Src/remote_app.c        >>> the Remote program (LED, terminal, joystick check)
│   ├── Core/Src/command_tx.c        every 20 ms: joystick -> command -> radio
│   ├── Core/Src/remote.c            one-joystick steering, ARM/DISARM, gear
│   ├── Core/Src/joystick.c          reads joystick 1 and the two buttons
│   └── Trolley_Transmitter.ioc      CubeMX settings (joystick inputs, serial port)
├── Trolley_Receiver/                THE TROLLEY BOARD
│   ├── Core/Inc/app_config.h        speed limit, smoothness, reverse wait
│   ├── Core/Inc/board_config.h      pins, wheel directions, left/right wheel
│   ├── Core/Src/trolley_app.c       >>> the Trolley program (states, safety, terminal)
│   ├── Core/Src/command_rx.c        receives and checks the commands
│   ├── Core/Src/motor.c             runs the two motor drivers (ramps, safe reverse)
│   ├── Core/Src/board_key.c         KEY button (LOCAL STOP)
│   └── Trolley_Receiver.ioc         CubeMX settings (motor speed outputs, serial port)
└── tools/compile_check.sh           builds both boards without STM32CubeIDE (for developers)
```

`main.c` of each board sets up the chip, then calls `App_Init()` once and
`App_Loop()` again and again.

---

## 14. Rules for changing the code

1. **Pins are only written in `board_config.h`.** Never type `GPIOB`,
   `GPIO_PIN_9` and so on in any other file.
2. **Simple pins** (LED, buttons, radio, EL, Z/F, Signal) are not in the `.ioc`
   file. Only the joystick inputs, the motor speed outputs (VR) and the serial
   ports are in the `.ioc`.
3. In files made by CubeMX (`main.c`, `stm32f4xx_it.c`, `stm32f4xx_hal_msp.c`),
   only write between `/* USER CODE BEGIN ... */` and `/* USER CODE END ... */`.
4. Code both boards need goes in `Common`.
5. When you move a wire, update the tables in [section 6](#6-wiring) in the
   same commit.
6. To check that both boards still build without STM32CubeIDE:
   `Trolley/tools/compile_check.sh` (needs `arm-none-eabi-gcc`). It only checks
   the build; always test on the real boards too.
