/**
  ******************************************************************************
  * @file    joystick.h
  * @brief   The driving joystick (joystick 1: X/Y on ADC1 + push button) and
  *          the gear button (joystick 2's push button).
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
  JOY_X = 0,      /* left (-) / right (+)     */
  JOY_Y,          /* back (-) / forward (+)   */
  JOY_AXIS_COUNT
} JoyAxis;

#define JOY_NORM_MAX   1000   /* normalised range is -1000..+1000 */

typedef struct
{
  uint16_t raw[JOY_AXIS_COUNT];   /* ADC 0..4095 (averaged)                        */
  int16_t  pos[JOY_AXIS_COUNT];   /* -1000..+1000 after centre, dead-zone, invert   */
  bool     arm_button;            /* joystick 1 button pressed (debounced)         */
  bool     gear_button;           /* joystick 2 button pressed (debounced)         */
} JoystickState;

/* Buttons + ADC. With JOY_AUTO_CENTRE_AT_BOOT the stick must be released
   while this runs (about 0.1 s). */
void     Joystick_Init(void);

/* Reads both axes and both buttons. Call regularly (buttons are debounced over time). */
void     Joystick_Read(JoystickState *state);

/* true if the stick is inside the dead-zone on both axes. */
bool     Joystick_IsReleased(const JoystickState *state);

/* One axis, raw ADC value averaged over 8 conversions. */
uint16_t Joystick_ReadRaw(JoyAxis axis);

/* Centre actually in use (from board_config.h or measured at start-up). */
uint16_t Joystick_GetCentre(JoyAxis axis);
bool     Joystick_CentreWasMeasured(void);

#ifdef __cplusplus
}
#endif

#endif /* JOYSTICK_H */
