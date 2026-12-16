/**
  ******************************************************************************
  * @file    motor.h
  * @brief   Two JYQD_V7.3E2 BLDC drivers: enable (EL), direction (Z/F),
  *          speed (PWM on VR) and speed feedback (Signal pulses).
  *
  *  Speeds are signed per mille: +1000 = 100 % forward, -1000 = 100 % reverse.
  *  Motor_SetTarget() only sets where to go; Motor_Update() (call it from the
  *  main loop) ramps the real output there with the limits of app_config.h,
  *  and makes every direction change go through 0 and wait until the wheel
  *  has stopped (MOTOR_REVERSE_DELAY_MS, MOTOR_REVERSE_MAX_WAIT_MS).
  *
  *  Pins and polarities: board_config.h. Ramps and limits: app_config.h.
  ******************************************************************************
  */
#ifndef MOTOR_H
#define MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "board_config.h"

typedef enum
{
  MOTOR_1 = 0,      /* "Motor Driver 1" (pins: MOTOR1_* in board_config.h) */
  MOTOR_2 = 1,      /* "Motor Driver 2" (pins: MOTOR2_* in board_config.h) */
  MOTOR_COUNT = 2
} MotorId;

/* Which driver is the left / right wheel: MOTOR_LEFT_DRIVER in board_config.h */
#define MOTOR_LEFT   ((MOTOR_LEFT_DRIVER == 1) ? MOTOR_1 : MOTOR_2)
#define MOTOR_RIGHT  ((MOTOR_LEFT_DRIVER == 1) ? MOTOR_2 : MOTOR_1)

/* Pins, PWM (duty 0), EL = STOP, speed-pulse interrupts. */
void     Motor_Init(void);

/* EL line: true = RUN allowed, false = STOP (driver output off at once). */
void     Motor_SetEnabled(MotorId m, bool enabled);
bool     Motor_IsEnabled(MotorId m);

/* Wanted speed, -1000..+1000 (limited to MOTOR_MAX_SPEED_PERCENT). */
void     Motor_SetTarget(MotorId m, int16_t velocity);
int16_t  Motor_GetTarget(MotorId m);

/* Speed applied right now (after ramping), -1000..+1000. */
int16_t  Motor_GetOutput(MotorId m);

/* true while a direction change is waiting at speed 0. */
bool     Motor_IsWaitingToReverse(MotorId m);

/* Both motors: target 0, ramped down. */
void     Motor_StopAll(void);

/* Both motors: PWM 0 and EL = STOP immediately, targets 0. */
void     Motor_EmergencyStop(void);

/* Call as often as possible from the main loop. */
void     Motor_Update(void);

/* Speed feedback from the Signal output (updated every 0.5 s). */
uint32_t Motor_GetSignalHz(MotorId m);
uint32_t Motor_GetRpm(MotorId m);
uint32_t Motor_GetSpeedKmh10(MotorId m);    /* wheel speed in 0.1 km/h (WHEEL_DIAMETER_MM) */
uint32_t Motor_GetPulseCount(MotorId m);    /* total since start */

const char *Motor_Name(MotorId m);          /* "M1" / "M2" */

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_H */
