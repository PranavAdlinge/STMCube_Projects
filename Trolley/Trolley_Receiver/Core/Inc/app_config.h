/**
  ******************************************************************************
  * @file    app_config.h   (Trolley_Receiver)
  * @brief   Motor settings used by motor.c. In Task 0 the motors are only
  *          held stopped (EL = STOP, PWM 0), so these values do not change
  *          what Task 0 does.
  *          Pins and motor wiring are in board_config.h.
  ******************************************************************************
  */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================================================================
 *  MOTOR BEHAVIOUR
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

#endif /* APP_CONFIG_H */
