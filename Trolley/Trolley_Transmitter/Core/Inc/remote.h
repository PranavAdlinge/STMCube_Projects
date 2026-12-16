/**
  ******************************************************************************
  * @file    remote.h
  * @brief   Turns the joystick into trolley drive commands (one-joystick
  *          driving), and handles ARM / DISARM and the speed gear.
  *          Behaviour settings: app_config.h (steering, gears, safety).
  ******************************************************************************
  */
#ifndef REMOTE_H
#define REMOTE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "joystick.h"
#include "trolley_protocol.h"

typedef enum
{
  REMOTE_EVENT_NONE = 0,
  REMOTE_EVENT_ARMED,
  REMOTE_EVENT_DISARMED,
  REMOTE_EVENT_ARM_REFUSED,      /* arm button pressed while the stick was pushed  */
  REMOTE_EVENT_BUTTON_IGNORED,   /* armed, button pressed while the stick was pushed */
  REMOTE_EVENT_ARM_BLOCKED,      /* arm button pressed during the joystick check   */
  REMOTE_EVENT_GEAR_LOW,
  REMOTE_EVENT_GEAR_HIGH,
  REMOTE_EVENT_DISARMED_NO_LINK  /* disarmed because the trolley stopped answering */
} RemoteEvent;

void        Remote_Init(void);

/* Handles the two buttons (call once per joystick reading):
   joystick 1 button = ARM / DISARM, only with the stick released;
   joystick 2 button = gear LOW / HIGH. */
RemoteEvent Remote_HandleButtons(const JoystickState *js);

/* Builds the next drive command (sequence number +1). */
void        Remote_MakeCommand(const JoystickState *js, TrolleyDrive *cmd);

/* The one-joystick mixing on its own: stick x (right +) and y (forward +),
   -1000..+1000 -> left / right wheel, -1000..+1000, before the gear limit. */
void        Remote_MixStick(int32_t x, int32_t y, int32_t *left, int32_t *right);

void        Remote_Disarm(void);
void        Remote_AllowArming(bool allowed);   /* false during the joystick check */
bool        Remote_IsArmed(void);
bool        Remote_IsHighGear(void);
const char *Remote_EventText(RemoteEvent ev);

#ifdef __cplusplus
}
#endif

#endif /* REMOTE_H */
