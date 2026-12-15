/**
  ******************************************************************************
  * @file    app_config.h   (Trolley_Receiver)
  * @brief   >>> WHICH TASK PROGRAM RUNS, AND HOW THE MOTORS BEHAVE <<<
  *
  *          Pins and motor wiring are NOT here (see board_config.h). Radio
  *          settings shared with the transmitter: Trolley/Common/Inc/radio_config.h.
  ******************************************************************************
  */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================================================================
 *  1. TASK SELECTION   (change, rebuild, flash)
 * ============================================================================
 *  Receiver programs, one per task of "Trolley Control - Task Breakdown":
 *    0  STM32 validation     : LED blink, serial terminal, KEY button input
 *    2  nRF24L01 link test   : receives the transmitter's test packets,
 *                              counts lost / corrupted ones (TX runs Task 2)
 *    3  BLDC driver test     : JYQD_V7.3E2 enable, speed, direction and
 *                              measured RPM, from the terminal (no radio)
 *    4  Command decoding     : receives joystick commands, checks and prints
 *                              them, motors stay OFF (TX runs Task 4)
 *    5  Complete system      : wireless speed and direction control of the
 *                              trolley, with failsafe (TX runs Task 5)
 *  Task 1 (joystick) runs on the transmitter only.
 */
#ifndef TROLLEY_TASK            /* (a -DTROLLEY_TASK=n build option overrides this line) */
#define TROLLEY_TASK            0
#endif

/* ============================================================================
 *  2. MOTOR BEHAVIOUR   (Task 3 and Task 5)
 * ============================================================================
 *  Speeds are in per mille: 1000 = 100 % PWM duty on VR.
 *
 *  MOTOR_MAX_SPEED_PERCENT : hard limit on the receiver, whatever the remote
 *                            asks (10..100).
 *  MOTOR_ACCEL_PER_S       : how fast the speed may rise, per mille per second
 *                            (1000 = 0 -> 100 % in 1 s). Lower = gentler start.
 *  MOTOR_DECEL_PER_S       : how fast the speed may fall (braking / stopping).
 *  MOTOR_REVERSE_DELAY_MS  : before changing direction the motor is ramped to 0
 *                            and held there this long, so the driver never
 *                            reverses a spinning motor.
 */
#define MOTOR_MAX_SPEED_PERCENT 100
#define MOTOR_ACCEL_PER_S       800
#define MOTOR_DECEL_PER_S       2000
#define MOTOR_REVERSE_DELAY_MS  500
#define MOTOR_UPDATE_PERIOD_MS  10      /* ramp step interval */

/* ============================================================================
 *  3. TASK 3 (motor test from the terminal)
 * ============================================================================
 *  Lift the wheels off the ground before testing!
 *  TASK3_MAX_PERCENT : highest speed the test allows (the '9' key and '+').
 *  TASK3_STEP_PERCENT: change per '+' / '-' key press.
 *  TASK3_AUTO_STEP_MS: how long each step of the automatic test ('a') lasts.
 */
#define TASK3_MAX_PERCENT       60
#define TASK3_STEP_PERCENT      5
#define TASK3_AUTO_STEP_MS      3000
#define TASK3_PRINT_PERIOD_MS   500

/* ============================================================================
 *  4. TASK 4 / TASK 5 (radio control)
 * ============================================================================
 *  REQUIRE_NEUTRAL_AFTER_LINK_LOSS 1: after the failsafe has stopped the
 *  trolley, it only drives again once a command with both wheels at 0 (sticks
 *  released) or DISARMED has been received. Recommended.
 */
#define REQUIRE_NEUTRAL_AFTER_LINK_LOSS 1
#define TASK4_PRINT_PERIOD_MS   200     /* decoded command, 5 lines/s */
#define TASK5_PRINT_PERIOD_MS   1000    /* status line, 1 line/s      */


/* ---- checks (do not edit) ---------------------------------------------- */
#if (TROLLEY_TASK == 1)
#error "app_config.h: Task 1 (joystick) runs on the TRANSMITTER. Build Trolley_Transmitter with TROLLEY_TASK 1."
#endif
#if (TROLLEY_TASK != 0) && (TROLLEY_TASK != 2) && (TROLLEY_TASK != 3) && (TROLLEY_TASK != 4) && (TROLLEY_TASK != 5)
#error "app_config.h: TROLLEY_TASK must be 0, 2, 3, 4 or 5 on the receiver"
#endif
#if (MOTOR_MAX_SPEED_PERCENT < 10) || (MOTOR_MAX_SPEED_PERCENT > 100)
#error "app_config.h: MOTOR_MAX_SPEED_PERCENT must be 10..100"
#endif
#if (MOTOR_ACCEL_PER_S < 50) || (MOTOR_DECEL_PER_S < 50) || (MOTOR_ACCEL_PER_S > 100000) || (MOTOR_DECEL_PER_S > 100000)
#error "app_config.h: MOTOR_ACCEL_PER_S / MOTOR_DECEL_PER_S must be 50..100000"
#endif
#if ((MOTOR_ACCEL_PER_S * MOTOR_UPDATE_PERIOD_MS) < 1000) || ((MOTOR_DECEL_PER_S * MOTOR_UPDATE_PERIOD_MS) < 1000)
#error "app_config.h: ramp too slow for MOTOR_UPDATE_PERIOD_MS (needs at least 1 per mille per step)"
#endif
#if (TASK3_MAX_PERCENT < 5) || (TASK3_MAX_PERCENT > 100) || (TASK3_STEP_PERCENT < 1) || (TASK3_STEP_PERCENT > 50)
#error "app_config.h: TASK3_MAX_PERCENT must be 5..100 and TASK3_STEP_PERCENT 1..50"
#endif

#endif /* APP_CONFIG_H */
