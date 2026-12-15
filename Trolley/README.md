# Trolley — wireless BLDC trolley (2 × STM32F401 Black Pill)

A hand-held **transmitter** (two joysticks + nRF24L01) sends speed and direction
commands by radio to the **receiver** on the trolley (nRF24L01 + two JYQD_V7.3E2
BLDC motor drivers).

The firmware is split by task, following *Trolley Control – Task Breakdown*.
Each board has one firmware project. You pick the task program with one line,
`TROLLEY_TASK`, in that project's `Core/Inc/app_config.h`.

| Task | Transmitter (`Trolley_Transmitter`) | Receiver (`Trolley_Receiver`) |
|------|-------------------------------------|-------------------------------|
| 0 STM32 validation | LED, serial terminal, joystick buttons | LED, serial terminal, KEY button |
| 1 Joystick interface | raw X/Y, min / max / centre / dead-zone | — |
| 2 nRF24L01 communication | sends numbered test packets, counts ACKs | receives them, counts lost / bad |
| 3 BLDC driver testing | — | enable, speed, direction, RPM from the terminal |
| 4 Joystick → nRF integration | joystick → velocity / speed / direction commands | decodes and checks the commands (motors off) |
| 5 Complete system | final remote | final trolley firmware with failsafe |

For Tasks 2, 4 and 5, flash **both** boards with the **same** task number.

## Folder layout

```
Trolley/
├── Common/                      shared by both projects (one copy, linked into each)
│   ├── Inc/radio_config.h       <- radio channel, data rate, power, address (both boards)
│   ├── Inc/trolley_protocol.h   16-byte packet format (DRIVE / PING) + CRC
│   ├── Src/nrf24.c              nRF24L01 driver (software SPI)
│   ├── Src/console.c            printf() over the UART, key input, start-up banner
│   └── Src/board_led.c          status LED
├── Trolley_Transmitter/         STM32CubeIDE project for the remote
│   ├── Core/Inc/board_config.h  <- transmitter pins + joystick calibration
│   ├── Core/Inc/app_config.h    <- TROLLEY_TASK, drive mode, gears
│   ├── Core/Src/task0_validation.c, task1_joystick.c, task2_nrf_link.c,
│   │   task4_joystick_nrf.c, task5_remote.c, joystick.c, remote.c
│   └── Trolley_Transmitter.ioc  ADC1 (joysticks), USART1 (terminal)
├── Trolley_Receiver/            STM32CubeIDE project for the trolley
│   ├── Core/Inc/board_config.h  <- receiver pins + motor polarity
│   ├── Core/Inc/app_config.h    <- TROLLEY_TASK, ramps, speed limit
│   ├── Core/Src/task0_validation.c, task2_nrf_link.c, task3_motor_test.c,
│   │   task4_command_rx.c, task5_trolley.c, motor.c, command_rx.c
│   └── Trolley_Receiver.ioc     TIM1 PWM (motor speed), USART2 (terminal)
└── tools/compile_check.sh       command-line compile of every task (no IDE needed)
```

## Opening the projects

1. STM32CubeIDE → **File → Import → General → Existing Projects into Workspace**.
2. *Select root directory* → the **`Trolley`** folder. Both `Trolley_Transmitter` and
   `Trolley_Receiver` are listed: tick both. **Do not** tick "Copy projects into
   workspace", because the `Common` folder is linked from `Trolley/Common`.
3. Finish. Build each project with the hammer button.

## Wiring

All grounds must be connected together: the Black Pill GND, both motor drivers' GND,
and the battery minus.

### Transmitter (remote)

| Function | Module pin | Black Pill pin | Changed in |
|----------|-----------|----------------|------------|
| nRF24 CE | CE | **PB9** | `board_config.h` |
| nRF24 CSN | CSN | **PB8** | `board_config.h` |
| nRF24 SCK | SCK | **PB7** | `board_config.h` |
| nRF24 MOSI | MO | **PB6** | `board_config.h` |
| nRF24 MISO | MI | **PB5** | `board_config.h` |
| nRF24 power | VCC / GND | 5V / GND (HW-200 adapter has a 3.3 V regulator) | — |
| Joystick 1 X | X | **PA0** (ADC1_IN0) | `Trolley_Transmitter.ioc` |
| Joystick 1 Y | Y | **PA1** (ADC1_IN1) | `Trolley_Transmitter.ioc` |
| Joystick 1 button | B | **PA2** | `board_config.h` |
| Joystick 2 X | X | **PA3** (ADC1_IN3) | `Trolley_Transmitter.ioc` |
| Joystick 2 Y | Y | **PA4** (ADC1_IN4) | `Trolley_Transmitter.ioc` |
| Joystick 2 button | B | **PA5** | `board_config.h` |
| Joystick power | V / G | **3V3** / GND (not 5 V) | — |
| Terminal TX → adapter RX | | **PA9** (USART1_TX) | `Trolley_Transmitter.ioc` |
| Terminal RX ← adapter TX | | **PA10** (USART1_RX) | `Trolley_Transmitter.ioc` |
| Status LED | | PC13 (on-board) | `board_config.h` |

### Receiver (trolley)

| Function | Driver / module pin | Black Pill pin | Changed in |
|----------|--------------------|----------------|------------|
| Driver 1 enable | EL | **PA5** | `board_config.h` |
| Driver 1 direction | Z/F | **PB10** | `board_config.h` |
| Driver 1 speed pulses | Signal | **PB2** | `board_config.h` |
| Driver 1 speed | VR | **PA9** (TIM1_CH2 PWM) | `Trolley_Receiver.ioc` |
| Driver 2 enable | EL | **PA6** | `board_config.h` |
| Driver 2 direction | Z/F | **PB1** | `board_config.h` |
| Driver 2 speed pulses | Signal | **PB0** | `board_config.h` |
| Driver 2 speed | VR | **PA8** (TIM1_CH1 PWM) | `Trolley_Receiver.ioc` |
| nRF24 CE / CSN / SCK / MOSI / MISO | CE / CSN / SCK / MO / MI | **PB9 / PB8 / PB7 / PB6 / PB5** | `board_config.h` |
| Terminal TX → adapter RX | | **PA2** (USART2_TX) | `Trolley_Receiver.ioc` |
| Terminal RX ← adapter TX | | **PA3** (USART2_RX) | `Trolley_Receiver.ioc` |
| Local STOP button | | PA0 (on-board KEY) | `board_config.h` |
| Status LED | | PC13 (on-board) | `board_config.h` |

Driver 1 is the left wheel by default (`MOTOR_LEFT_DRIVER` in the receiver's
`board_config.h`).

**Moving a pin.** For a pin marked `board_config.h`, edit its `..._PORT_LETTER` /
`..._PIN_NUMBER` lines there and rebuild. For a pin marked `.ioc`, change it in CubeMX,
regenerate the code, then update the comment in `board_config.h` and this table.

### Notes on the wiring

- **nRF24 on PB5–PB9 uses software SPI.** These pins are not a hardware SPI pin set
  on the STM32F401: SCK cannot be on PB7. The driver generates SPI itself at about 1.5 MHz,
  which is plenty for 16-byte packets. If you later rewire to PB3 (SCK), PB4 (MISO)
  and PB5 (MOSI), hardware SPI1 becomes possible, but the code doesn't need it.
- **Serial terminal.** The USB-C socket of the Black Pill is *not* a serial port.
  Use a 3.3 V USB-UART adapter (CP2102, CH340, FT232…). Settings: 115200 baud, 8 data
  bits, no parity, 1 stop bit, no flow control. Any terminal works: PuTTY, Tera
  Term, the Arduino Serial Monitor, or STM32CubeIDE → *Window → Show View →
  Console → Command Shell Console → Serial Port*. The transmitter uses USART1
  (PA9/PA10), because PA2/PA3 are taken by the joysticks. The receiver uses USART2
  (PA2/PA3), because PA9 is the motor PWM.
- **Transmitter KEY button.** On the Black Pill, KEY is wired to PA0, which is also
  joystick 1 X. Don't press KEY on the transmitter.
- **Driver Signal outputs.** With the motor turning slowly, measure the Signal pin
  with a multimeter. If it goes above 3.3 V, put a divider on each Signal wire
  (10 kΩ in series, 20 kΩ to GND). PB2 is the BOOT1 pin, which has a resistor to GND on
  the board. If the driver's Signal output is open-collector, add a 4.7 kΩ pull-up
  from PB2 to 3V3.
- **EL at power-up.** The JYQD runs when EL is high *or unconnected*. The firmware
  sets EL = STOP right after reset, in every task. For extra safety during flashing or
  reset, you can add a 10 kΩ resistor from each EL pin to GND.
- **nRF24 power.** Use the HW-200 adapters on 5 V, as now. A motor starting can pull
  the supply down. If the receiver reports `radio restarts`, add a 100 µF capacitor at
  the adapter's VCC/GND.

## Running a task

1. Open `Core/Inc/app_config.h` of the project and set `#define TROLLEY_TASK n`.
2. Build, then flash with an ST-Link (**Run → Run As → STM32 C/C++ Application**) or by
   USB DFU (see [LED_Blink/README.md](../LED_Blink/README.md#3-flash-and-run)).
3. Open the terminal (115200 8N1). Press NRST. A banner shows the board, the task,
   the clock (must read 84000000 Hz) and the reset cause. Press `h` for the keys.

The radio settings in `Common/Inc/radio_config.h` (channel 76, 250 kbps, 0 dBm,
address `TRLY1`, 50 commands/s, 300 ms failsafe) are compiled into both boards. If
you change them, rebuild and flash **both** boards.

---

### Task 0 — STM32 validation (both boards)

Set `TROLLEY_TASK 0` in both projects and flash each board.

| Check | Expected |
|-------|----------|
| Banner | `Core clock : 84000000 Hz`, chip ID, `Reset by : NRST pin` after pressing reset |
| GPIO output | LED blinks at 1 Hz; `l` stops/starts it |
| GPIO input | TX: `[GPIO] J1 button PRESSED` when you push the stick down. RX: `[GPIO] KEY PRESSED` |
| Serial out | `uptime 1 s | main loop … /s` every second |
| Serial in | typing `a` prints `[UART] received 'a' (0x61)` |

The receiver also holds both motor drivers stopped (EL = STOP, PWM 0).

### Task 1 — Joystick interface (transmitter)

Set `TROLLEY_TASK 1` in `Trolley_Transmitter`.

1. Power up with the sticks released. The first second measures each axis's centre
   and noise.
2. Move each stick slowly around its full circle a few times. `min/max` fills in.
3. Release the sticks and press `c`. Repeat about 5 times: this measures how far from
   the centre the springs return.
4. Press `p`. Copy the printed `#define` block into the transmitter's `board_config.h`,
   section 6. Rebuild and flash.
5. Check that `n` reads 0 at rest, about ±1000 at the ends, and is **positive** for
   stick **forward** (Y) and **right** (X). If an axis has the wrong sign, set
   `JOYn_x_INVERT 1`.

Record the values for the report. The line format is:
`J1 X 2047 n   +0  Y 2051 n   +0  B- | J2 X … | min/max 12-4085 …`

### Task 2 — nRF24L01 communication (both boards)

Set `TROLLEY_TASK 2` in both projects and flash both boards.

- Both boards print `[nRF24] module found and configured` and a register dump. The
  channel, data rate and `TX_ADDR`/`RX_ADDR_P0` must match on both.
- Transmitter, every second: `[TX] seq … | sent 20 ok 20 (100%) no-ack 0 … retries avg 0.0`
- Receiver, every second: `[RX] rx 20/s lost 0 bad 0 strong 20 | … (100% delivered)`
- Switch the receiver off: the transmitter shows `no-ack 20`. Switch it on again: it
  recovers by itself.
- Walk away with the transmitter to find the range: `lost` and `retries` go up first.
- `bad` should stay at 0.

If the module is not found, the message says which line is likely at fault (MISO
always high, always low, or garbled data).

### Task 3 — BLDC motor driver test (receiver)

Set `TROLLEY_TASK 3` in `Trolley_Receiver`. **Lift the wheels off the ground.** Speed
is limited to `TASK3_MAX_PERCENT` (60 %).

| Key | Action |
|-----|--------|
| `1` `2` `3` | select driver 1, driver 2, or both |
| `e` / `d` | enable (EL = RUN) / disable (EL = STOP) |
| `+` / `-` / `0` / `m` | speed +5 % / −5 % / 0 / test maximum |
| `f` / `r` | forward / reverse (ramps to 0, pauses 0.5 s, then turns) |
| `a` | automatic test: +20, +40, +60, 0, −20, −40, −60, 0 %, then a table of RPM per step |
| space, `x`, KEY button | stop everything at once |

Status every 0.5 s:
`*M1 EL RUN  tgt  +300 out  +300 | sig  135 Hz  180 rpm (pulses 5120)`

What to check:
- `e` then `+`: the motor starts, and RPM rises with each `+`.
- `d` while running: the motor stops, even though the PWM stays on (this tests EL).
- `r`: the motor slows to 0, pauses, then runs the other way.
- With `f`, each wheel must turn so that the trolley would go **forward**. If one
  doesn't, flip its `MOTORx_DIR_INVERT` in `board_config.h`.
- Turn a wheel one full turn by hand (drivers powered, EL = STOP). The pulse count
  must rise by `MOTOR_SIGNAL_PULSES_PER_REV` (45 by default). If not, set it to what
  you see, so the RPM figures are right.
- Use `a` to record the speed → RPM table for the report.

If EL or Z/F act the opposite way on your drivers, flip `MOTOR_EL_RUN_LEVEL` or
`MOTOR_DIR_FORWARD_LEVEL`. If the top speed stays well below what the onboard pot
gives, the driver may need 5 V PWM: see Troubleshooting.

### Task 4 — Joystick → nRF integration (both boards, motors off)

Set `TROLLEY_TASK 4` in both projects and flash both boards.

The transmitter converts the sticks into a **velocity** (forward/back), a **turn**
(left/right), and per wheel a **speed** (0–1000 ‰) and **direction**
(FWD/REV/STOP). It sends them 50 times a second in a 16-byte packet with a CRC
(format: `Common/Inc/trolley_protocol.h`).

- Transmitter: `#  1234 J1y  +620 J2x  -150 | V  +248 T   -36 | L FWD   212  R FWD   284 | disarmed LOW  | link 100% r0.0`
- Receiver: `#  1234 V  +248 T   -36 | L FWD   212  R FWD   284 | disarmed LOW  | would drive M1    +0 M2    +0`
  and every second `[stats] rx 50/s lost 0 bad 0 …`

Check:
- The values on both terminals are identical for the same `#` sequence number.
- Stick forward gives `FWD` on both wheels. Stick right makes the left wheel faster
  (arcade mode). Stick released gives `STOP`/`0`.
- Joystick 1 button with the sticks released → `ARMED`, and the receiver's
  "would drive" values follow the sticks. Press again → `disarmed`, and "would drive"
  shows 0. Pressing the button while holding a stick → `NOT armed`.
- Joystick 2 button toggles `LOW` (40 %) / `HIGH` (100 %) gear.
- Switch the transmitter off: the receiver prints `LINK LOST` within 0.3 s.

Drive layout (`DRIVE_MODE` in the transmitter's `app_config.h`):
- arcade, two sticks: J1 Y = speed, J2 X = steering. This is the default.
- arcade, one stick: J1 does both.
- tank: J1 Y = left wheel, J2 Y = right wheel.

### Task 5 — Complete system (both boards)

Set `TROLLEY_TASK 5` in both projects and flash both boards. Start with the wheels off
the ground.

1. Switch both on. Transmitter LED: slow blink (link OK, disarmed). Receiver: slow
   blink.
2. Release both sticks and press the joystick 1 button → **ARMED**. Both LEDs light
   solid. The trolley now follows the sticks. Speed changes are ramped (0 → 100 % in
   1.25 s), and direction changes stop first.
3. Joystick 2 button switches between low and high gear.

Safety behaviour to verify, and record for the report:

| Test | Expected |
|------|----------|
| Switch the transmitter off while driving | Within 0.3 s the receiver prints `DRIVING -> NO LINK (failsafe)`, both wheels ramp to 0, EL = STOP, and the LED blinks fast |
| Switch the transmitter on again | The trolley does **not** move. The remote disarmed itself after 1 s without link; arm again with the sticks released |
| Short link loss (< 1 s) while holding a stick | After the link returns the receiver shows `release sticks` until both sticks are released |
| Press the KEY button on the receiver | `LOCAL STOP`: motors off at once until KEY is pressed again |
| Hold full speed, then pull the stick fully back | The wheel ramps to 0, pauses 0.5 s, then reverses |

The receiver prints once per second:
`[trolley] DRIVING | rx 50/s lost 0 bad 0 | L +400 (160 rpm) R +380 (152 rpm) | EL RUN/RUN | failsafes 0 radio restarts 0`

`lost`, `failsafes` and `radio restarts` over a test drive give the communication
reliability.

---

## Settings at a glance

| What | File | Setting |
|------|------|---------|
| Which task runs | `<project>/Core/Inc/app_config.h` | `TROLLEY_TASK` |
| Any pin | `<project>/Core/Inc/board_config.h` (plain GPIO) or the `.ioc` (ADC / PWM / UART) | see the tables above |
| Radio channel / rate / power / address | `Common/Inc/radio_config.h` | `RADIO_*` (both boards) |
| Failsafe time | `Common/Inc/radio_config.h` | `RADIO_LINK_TIMEOUT_MS` (300 ms) |
| Joystick calibration, invert | transmitter `board_config.h` | `JOYn_*`, `JOY_DEADZONE` |
| Drive layout, steering, gears | transmitter `app_config.h` | `DRIVE_MODE`, `STEERING_PERCENT`, `GEAR_*` |
| Motor direction per wheel, left/right | receiver `board_config.h` | `MOTORx_DIR_INVERT`, `MOTOR_LEFT_DRIVER` |
| EL / Z/F logic levels | receiver `board_config.h` | `MOTOR_EL_RUN_LEVEL`, `MOTOR_DIR_FORWARD_LEVEL` |
| Speed limit, acceleration, braking | receiver `app_config.h` | `MOTOR_MAX_SPEED_PERCENT`, `MOTOR_ACCEL_PER_S`, `MOTOR_DECEL_PER_S` |
| Pause before reversing | receiver `app_config.h` | `MOTOR_REVERSE_DELAY_MS` |

## Troubleshooting

| Symptom | Cause / fix |
|---------|-------------|
| Nothing in the terminal | Adapter TX/RX swapped, or GND not connected. Transmitter: PA9/PA10. Receiver: PA2/PA3. Check 115200 baud. |
| Clock is not 84000000, or the LED blinks fast (~5×/s) right away | `Error_Handler()`: the 25 MHz crystal did not start. |
| `[nRF24] NOT DETECTED … MISO is always high` | MI wire or module power. Check 5V/GND on the adapter. |
| `… data is garbled` | SCK/MOSI/CSN swapped or wires too long. Try `NRF_SPI_HALF_PERIOD_NS 1000`. |
| `Settings did not stick … not an nRF24L01+` | A plain nRF24L01 or a clone without 250 kbps. Set `RADIO_DATA_RATE_KBPS 1000` in `radio_config.h` and flash both boards. |
| TX shows `no-ack`, RX shows nothing | Receiver not running the same task, different `radio_config.h` (reflash both), or the modules are too close with PA+LNA at 0 dBm. Move them > 1 m apart or set `RADIO_PA_LEVEL_DBM -12`. |
| Receiver: `radio restarts` count rises when motors start | Supply dip on the nRF module. Add 100 µF at the adapter, power the logic from a separate regulator, and twist the motor wires. |
| Motor doesn't run in Task 3 although `EL RUN` and speed > 0 | Driver GND not shared, VR not on PA9/PA8, or EL logic is inverted: try `MOTOR_EL_RUN_LEVEL 0`. Check that the driver's onboard pot / PWM jumper allows external speed control. |
| Top speed too low | The JYQD may read VR as 0–5 V and the board gives 3.3 V. Fix: in `Trolley_Receiver.ioc`, set PA8/PA9 *GPIO mode* to *Alternate Function Open Drain*, regenerate, and add a 1 kΩ pull-up from each VR wire to the driver's 5 V. The duty cycle stays the same, but the high level becomes 5 V. |
| RPM always 0 | Signal wire, pull-up (PB2 needs an external 4.7 kΩ to 3V3 if the output is open-collector), or `MOTOR_SIGNAL_PULSES_PER_REV`. |
| Trolley spins instead of going straight | One wheel's direction: flip `MOTOR1_DIR_INVERT` or `MOTOR2_DIR_INVERT`. |
| Steering is the wrong way | `MOTOR_LEFT_DRIVER` (swap 1↔2), or `JOY2_X_INVERT`. |
| Trolley creeps with the sticks released | Increase `JOY_DEADZONE`, or redo Task 1. |

## Compile check without STM32CubeIDE

`tools/compile_check.sh` builds every task of both boards with `arm-none-eabi-gcc`,
using the same flags, defines and linker script as the `.cproject` files. Warnings
are errors for the project code. Output goes to a temporary folder.

```
Trolley/tools/compile_check.sh                       # everything
Trolley/tools/compile_check.sh Trolley_Receiver 3    # one board, one task
```

This only checks that the code builds. Behaviour must be confirmed on the hardware
with the task steps above.

## Rules for changing the code

Same as the whole repo (see [AGENTS.md](../AGENTS.md)):
- No pin numbers outside `board_config.h`.
- Plain GPIO pins stay out of the `.ioc`.
- In CubeMX-generated files (`main.c`, `stm32f4xx_it.c`, `stm32f4xx_hal_msp.c`), only
  write between `/* USER CODE BEGIN … */` and `/* USER CODE END … */`.
- Code shared by both boards goes in `Common/`.
- When a pin changes, update the tables in this README in the same commit.
