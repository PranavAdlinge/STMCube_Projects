/**
  ******************************************************************************
  * @file    remote.h
  * @brief   Turns joystick readings into trolley drive commands
  *          (velocity, turn, and per-wheel speed + direction), and handles
  *          ARM / DISARM and the speed gear. Used by Task 4 and Task 5.
  *          Behaviour settings: app_config.h (DRIVE_MODE, gears, steering).
  ******************************************************************************
  */
#ifndef REMOTE_H
#define REMOTE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "joystick.h"
#include "trolley_protocol.h"

typedef enum
{
  REMOTE_EVENT_NONE = 0,
  REMOTE_EVENT_ARMED,
  REMOTE_EVENT_DISARMED,
  REMOTE_EVENT_ARM_REFUSED,     /* button pressed while a stick was not centred */
  REMOTE_EVENT_GEAR_LOW,
  REMOTE_EVENT_GEAR_HIGH,
  REMOTE_EVENT_DISARMED_NO_LINK /* disarmed because the trolley stopped answering */
} RemoteEvent;

void        Remote_Init(void);

/* Handles the buttons (call once per joystick reading):
   joystick 1 button = arm / disarm, joystick 2 button = gear. */
RemoteEvent Remote_HandleButtons(const JoystickState *js);

/* Builds the next drive command (sequence number +1). */
void        Remote_MakeCommand(const JoystickState *js, TrolleyDrive *cmd);

void        Remote_Disarm(void);
bool        Remote_IsArmed(void);
bool        Remote_IsHighGear(void);
const char *Remote_EventText(RemoteEvent ev);
const char *Remote_DriveModeName(void);

#ifdef __cplusplus
}
#endif

#endif /* REMOTE_H */
