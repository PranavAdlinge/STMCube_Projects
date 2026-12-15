/**
  ******************************************************************************
  * @file    app_config.h   (Trolley_Transmitter)
  * @brief   >>> WHICH TASK PROGRAM RUNS, AND HOW THE REMOTE BEHAVES <<<
  *
  *          Pins are NOT here (see board_config.h). Radio settings shared with
  *          the receiver are in Trolley/Common/Inc/radio_config.h.
  ******************************************************************************
  */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================================================================
 *  1. TASK SELECTION   (change, rebuild, flash)
 * ============================================================================
 *  Transmitter programs, one per task of "Trolley Control - Task Breakdown":
 *    0  STM32 validation     : LED blink, serial terminal, button inputs
 *    1  Joystick interface   : raw X/Y values, min / max / centre / dead-zone
 *    2  nRF24L01 link test   : sends numbered test packets, counts ACKs
 *                              (receiver must run Task 2 as well)
 *    4  Joystick -> nRF24    : joystick -> velocity / speed / direction
 *                              commands, sent by radio, printed in detail
 *                              (receiver runs Task 4)
 *    5  Complete system      : final remote-control firmware
 *                              (receiver runs Task 5)
 *  Task 3 (BLDC motor driver) runs on the receiver only.
 */
#ifndef TROLLEY_TASK            /* (a -DTROLLEY_TASK=n build option overrides this line) */
#define TROLLEY_TASK            0
#endif

/* ============================================================================
 *  2. DRIVING   (Task 4 and Task 5)
 * ============================================================================
 *  DRIVE_MODE:
 *    DRIVE_MODE_ARCADE_TWO_STICKS : joystick 1 forward/back = speed,
 *                                   joystick 2 left/right   = steering
 *    DRIVE_MODE_ARCADE_ONE_STICK  : joystick 1 does both (Y = speed, X = steering)
 *    DRIVE_MODE_TANK              : joystick 1 Y = left wheel, joystick 2 Y = right wheel
 */
#define DRIVE_MODE_ARCADE_TWO_STICKS  1
#define DRIVE_MODE_ARCADE_ONE_STICK   2
#define DRIVE_MODE_TANK               3

#define DRIVE_MODE              DRIVE_MODE_ARCADE_TWO_STICKS

/* Steering strength in the arcade modes, percent of full speed (10..100).
   Lower = gentler turns and slower turning on the spot. */
#define STEERING_PERCENT        60

/* The trolley steers by running its two wheels at different speeds (the
   front swivel wheels just follow). SPIN_ON_SPOT says when the two wheels
   may run in opposite directions (= turning on the spot). Arcade modes only.
     SPIN_ONLY_WHEN_STOPPED : only with the speed stick released. While driving,
                              the inside wheel slows down, at most to 0.
                              Smooth turns; recommended.
     SPIN_NEVER             : never. With the speed stick released, steering
                              does nothing.
     SPIN_ANY_TIME          : a hard turn at low speed may run the inside wheel
                              backwards (it first stops and waits
                              MOTOR_REVERSE_DELAY_MS on the receiver: jerky). */
#define SPIN_NEVER              0
#define SPIN_ONLY_WHEN_STOPPED  1
#define SPIN_ANY_TIME           2

#define SPIN_ON_SPOT            SPIN_ONLY_WHEN_STOPPED

/* Steering while reversing (arcade modes only):
     1 = like a car: stick right swings the BACK of the trolley to the right
     0 = like a robot: stick right always turns the trolley clockwise
         (seen from above), forward or backward */
#define REVERSE_STEERING_LIKE_CAR  1

/* Speed limit of the two gears, percent (10..100). Joystick 2 button
   switches gear. The trolley starts in low gear unless START_IN_HIGH_GEAR 1. */
#define GEAR_LOW_PERCENT        40
#define GEAR_HIGH_PERCENT       100
#define START_IN_HIGH_GEAR      0

/* ============================================================================
 *  3. SAFETY
 * ============================================================================
 *  The remote starts DISARMED: the receiver keeps the motors off.
 *  Press joystick 1 button with both sticks released to ARM; press it again
 *  to DISARM.
 *  DISARM_ON_LINK_LOSS_MS: if no packet is acknowledged by the receiver for
 *  this long (ms), the remote disarms itself, so the trolley does not drive
 *  off on its own when the link comes back. 0 = never.
 */
#define DISARM_ON_LINK_LOSS_MS  1000

/* ============================================================================
 *  4. TERMINAL OUTPUT
 * ============================================================================ */
#define TASK1_PRINT_PERIOD_MS   100     /* joystick values, 10 lines/s        */
#define TASK2_PING_PERIOD_MS    50      /* test packet every 50 ms = 20/s     */
#define TASK4_PRINT_PERIOD_MS   200     /* decoded command, 5 lines/s         */
#define TASK5_PRINT_PERIOD_MS   1000    /* status line, 1 line/s              */


/* ---- checks (do not edit) ---------------------------------------------- */
#if (TROLLEY_TASK == 3)
#error "app_config.h: Task 3 (BLDC motor driver) runs on the RECEIVER. Build Trolley_Receiver with TROLLEY_TASK 3."
#endif
#if (TROLLEY_TASK != 0) && (TROLLEY_TASK != 1) && (TROLLEY_TASK != 2) && (TROLLEY_TASK != 4) && (TROLLEY_TASK != 5)
#error "app_config.h: TROLLEY_TASK must be 0, 1, 2, 4 or 5 on the transmitter"
#endif
#if (DRIVE_MODE != DRIVE_MODE_ARCADE_TWO_STICKS) && (DRIVE_MODE != DRIVE_MODE_ARCADE_ONE_STICK) && (DRIVE_MODE != DRIVE_MODE_TANK)
#error "app_config.h: DRIVE_MODE must be one of the DRIVE_MODE_* values"
#endif
#if (STEERING_PERCENT < 10) || (STEERING_PERCENT > 100)
#error "app_config.h: STEERING_PERCENT must be 10..100"
#endif
#if (SPIN_ON_SPOT != SPIN_NEVER) && (SPIN_ON_SPOT != SPIN_ONLY_WHEN_STOPPED) && (SPIN_ON_SPOT != SPIN_ANY_TIME)
#error "app_config.h: SPIN_ON_SPOT must be SPIN_NEVER, SPIN_ONLY_WHEN_STOPPED or SPIN_ANY_TIME"
#endif
#if (REVERSE_STEERING_LIKE_CAR != 0) && (REVERSE_STEERING_LIKE_CAR != 1)
#error "app_config.h: REVERSE_STEERING_LIKE_CAR must be 0 or 1"
#endif
#if (GEAR_LOW_PERCENT < 10) || (GEAR_LOW_PERCENT > 100) || (GEAR_HIGH_PERCENT < 10) || (GEAR_HIGH_PERCENT > 100)
#error "app_config.h: GEAR_LOW_PERCENT and GEAR_HIGH_PERCENT must be 10..100"
#endif

#endif /* APP_CONFIG_H */
