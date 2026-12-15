/**
  ******************************************************************************
  * @file    joystick.h
  * @brief   Two analog joysticks (X/Y on ADC1 + push button each).
  *          Pins, ADC channels and calibration: board_config.h.
  ******************************************************************************
  */
#ifndef JOYSTICK_H
#define JOYSTICK_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
  JOY_AXIS_1X = 0,
  JOY_AXIS_1Y,
  JOY_AXIS_2X,
  JOY_AXIS_2Y,
  JOY_AXIS_COUNT
} JoyAxis;

#define JOY_NORM_MAX   1000   /* normalised range is -1000..+1000 */

typedef struct
{
  uint16_t raw[JOY_AXIS_COUNT];    /* ADC 0..4095 (averaged)                     */
  int16_t  norm[JOY_AXIS_COUNT];   /* -1000..+1000 after centre, dead-zone, invert */
  bool     btn1;                   /* joystick 1 button pressed (debounced)      */
  bool     btn2;                   /* joystick 2 button pressed (debounced)      */
} JoystickState;

/* Buttons + ADC. With JOY_AUTO_CENTRE_AT_BOOT the sticks must be released
   while this runs (about 0.2 s). */
void     Joystick_Init(void);

/* Reads all axes and buttons. Call regularly (buttons are debounced over time). */
void     Joystick_Read(JoystickState *state);

/* One axis, raw ADC value averaged over 8 conversions. */
uint16_t Joystick_ReadRaw(JoyAxis axis);

/* Raw -> -1000..+1000 using the calibration (centre, dead-zone, invert). */
int16_t  Joystick_Normalize(JoyAxis axis, uint16_t raw);

/* Centre actually in use (from board_config.h or measured at start-up). */
uint16_t Joystick_GetCentre(JoyAxis axis);
bool     Joystick_CentreWasMeasured(void);

const char *Joystick_AxisName(JoyAxis axis);

#ifdef __cplusplus
}
#endif

#endif /* JOYSTICK_H */
