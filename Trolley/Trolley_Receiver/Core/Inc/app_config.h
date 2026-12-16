/**
  ******************************************************************************
  * @file    app_config.h   (Trolley_Receiver = the board on the trolley)
  * @brief   How the motors and the trolley behave: speed limit, smooth
  *          starting / stopping, safety, and terminal output.
  *
  *          Pins and motor wiring are in board_config.h. Radio settings shared
  *          with the remote: Trolley/Common/Inc/radio_config.h.
  ******************************************************************************
  */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================================================================
 *  1. MOTOR BEHAVIOUR
 * ============================================================================
 *  Speeds are in per mille: 1000 = 100 % PWM duty on VR.
 *
 *  MOTOR_MAX_SPEED_PERCENT : hard limit on the trolley, whatever the remote
 *                            asks (10..100). 100 % = about 26 km/h.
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
 *  2. SAFETY
 * ============================================================================
 *  REQUIRE_NEUTRAL_AFTER_LINK_LOSS 1: after the failsafe has stopped the
 *  trolley (or after power-up), it only drives again once a command with
 *  both wheels at 0 (stick released) or DISARMED has been received.
 *  Recommended.
 *  (The failsafe time itself, RADIO_LINK_TIMEOUT_MS, is in radio_config.h.)
 */
#define REQUIRE_NEUTRAL_AFTER_LINK_LOSS 1

/* ============================================================================
 *  3. TERMINAL OUTPUT
 * ============================================================================ */
#define STATUS_PRINT_PERIOD_MS  1000    /* status line, 1 line/s            */
#define VERBOSE_PRINT_PERIOD_MS 200     /* 'v' key: 5 lines/s               */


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
#if (REQUIRE_NEUTRAL_AFTER_LINK_LOSS != 0) && (REQUIRE_NEUTRAL_AFTER_LINK_LOSS != 1)
#error "app_config.h: REQUIRE_NEUTRAL_AFTER_LINK_LOSS must be 0 or 1"
#endif

#endif /* APP_CONFIG_H */
