/**
  ******************************************************************************
  * @file    app_config.h   (Trolley_Receiver)
  * @brief   How the motors and the trolley behave: speed limit, smooth
  *          starting / stopping, the Task 3 test, and terminal output.
  *
  *          The TASK NUMBER is not here: it is chosen for both boards in
  *          Trolley/Common/Inc/select_task.h.
  *          Pins and motor wiring are in board_config.h. Radio settings shared
  *          with the transmitter: Trolley/Common/Inc/radio_config.h.
  ******************************************************************************
  */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================================================================
 *  1. MOTOR BEHAVIOUR   (Task 3 and Task 5)
 * ============================================================================
 *  Speeds are in per mille: 1000 = 100 % PWM duty on VR.
 *
 *  MOTOR_MAX_SPEED_PERCENT : hard limit on the receiver, whatever the remote
 *                            asks (10..100).
 *  MOTOR_ACCEL_PER_S       : how fast the speed may rise, per mille per second
 *                            (1000 = 0 -> 100 % in 1 s). Lower = gentler start.
 *  MOTOR_DECEL_PER_S       : how fast the speed may fall (braking / stopping).
 *  MOTOR_REVERSE_DELAY_MS  : before changing direction the motor is ramped to 0
 *                            and the wheel must have stopped turning: no speed
 *                            pulse (Signal) for this long. The heavy hub motors
 *                            (about 3 kg each) keep rolling after the PWM is 0,
 *                            and the driver must not reverse a spinning motor.
 *  MOTOR_REVERSE_MAX_WAIT_MS: if the wheel still turns after this long at 0
 *                            (for example on a slope), turn anyway.
 */
#define MOTOR_MAX_SPEED_PERCENT 100
#define MOTOR_ACCEL_PER_S       800
#define MOTOR_DECEL_PER_S       2000
#define MOTOR_REVERSE_DELAY_MS  3000
#define MOTOR_REVERSE_MAX_WAIT_MS 6000
#define MOTOR_UPDATE_PERIOD_MS  10      /* ramp step interval */

/* ============================================================================
 *  2. TASK 3 (motor test from the terminal)
 * ============================================================================
 *  Lift the wheels off the ground before testing!
 *  TASK3_MAX_PERCENT : highest speed the test allows (the 'm' key; '+' stops there).
 *                      The automatic test ('a') runs at 1/3, 2/3 and all of it.
 *                      Only Task 3 uses it; the trolley itself (Task 5) is
 *                      limited by MOTOR_MAX_SPEED_PERCENT.
 *  TASK3_STEP_PERCENT: change per '+' / '-' key press.
 *  TASK3_AUTO_STEP_MS: how long each step of the automatic test ('a') lasts
 *                      (counted after any wait for a direction change).
 */
#define TASK3_MAX_PERCENT       30
#define TASK3_STEP_PERCENT      5
#define TASK3_AUTO_STEP_MS      3000
#define TASK3_PRINT_PERIOD_MS   500

/* ============================================================================
 *  3. TASK 4 / TASK 5 (radio control)
 * ============================================================================
 *  REQUIRE_NEUTRAL_AFTER_LINK_LOSS 1: after the failsafe has stopped the
 *  trolley, it only drives again once a command with both wheels at 0 (sticks
 *  released) or DISARMED has been received. Recommended.
 */
#define REQUIRE_NEUTRAL_AFTER_LINK_LOSS 1
#define TASK4_PRINT_PERIOD_MS   200     /* decoded command, 5 lines/s */
#define TASK5_PRINT_PERIOD_MS   1000    /* status line, 1 line/s      */


/* ---- checks (do not edit) ---------------------------------------------- */
#if (MOTOR_MAX_SPEED_PERCENT < 10) || (MOTOR_MAX_SPEED_PERCENT > 100)
#error "app_config.h: MOTOR_MAX_SPEED_PERCENT must be 10..100"
#endif
#if (MOTOR_ACCEL_PER_S < 50) || (MOTOR_DECEL_PER_S < 50) || (MOTOR_ACCEL_PER_S > 100000) || (MOTOR_DECEL_PER_S > 100000)
#error "app_config.h: MOTOR_ACCEL_PER_S / MOTOR_DECEL_PER_S must be 50..100000"
#endif
#if ((MOTOR_ACCEL_PER_S * MOTOR_UPDATE_PERIOD_MS) < 1000) || ((MOTOR_DECEL_PER_S * MOTOR_UPDATE_PERIOD_MS) < 1000)
#error "app_config.h: ramp too slow for MOTOR_UPDATE_PERIOD_MS (needs at least 1 per mille per step)"
#endif
#if (MOTOR_REVERSE_MAX_WAIT_MS < MOTOR_REVERSE_DELAY_MS)
#error "app_config.h: MOTOR_REVERSE_MAX_WAIT_MS must not be smaller than MOTOR_REVERSE_DELAY_MS"
#endif
#if (TASK3_MAX_PERCENT < 5) || (TASK3_MAX_PERCENT > 100) || (TASK3_STEP_PERCENT < 1) || (TASK3_STEP_PERCENT > 50)
#error "app_config.h: TASK3_MAX_PERCENT must be 5..100 and TASK3_STEP_PERCENT 1..50"
#endif

#endif /* APP_CONFIG_H */
