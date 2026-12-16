/**
  ******************************************************************************
  * @file    remote.c
  * @brief   Joystick -> drive command conversion. See remote.h.
  *
  *  The trolley has two driven wheels (left and right) and free swivel
  *  wheels at the front, so it steers by giving the two wheels different
  *  speeds ("differential drive").
  *
  *  Arcade mixing (DRIVE_MODE_ARCADE_*):
  *     throttle = forward/back stick (-1000..+1000)
  *     steer    = left/right stick * STEERING_PERCENT
  *     left  wheel = throttle + steer
  *     right wheel = throttle - steer
  *     When reversing with REVERSE_STEERING_LIKE_CAR 1, steer is flipped, so
  *     "stick right" swings the back of the trolley to the right, like a car.
  *     SPIN_ON_SPOT then decides whether a wheel may run against the throttle:
  *       SPIN_ONLY_WHEN_STOPPED : while driving, the inside wheel only slows
  *                                down to 0; with the speed stick released the
  *                                wheels turn opposite ways (turn on the spot)
  *       SPIN_NEVER             : no wheel ever runs against the throttle;
  *                                no turning with the speed stick released
  *       SPIN_ANY_TIME          : no limit
  *     (both wheels are scaled down together if one goes past 1000, so the
  *      ratio and therefore the curve radius is kept)
  *  Tank mode: left stick Y = left wheel, right stick Y = right wheel.
  *  Then the gear limit (GEAR_LOW_PERCENT / GEAR_HIGH_PERCENT) is applied.
  *  Each wheel value is sent as speed (0..1000) + direction (FWD/REV/STOP).
  ******************************************************************************
  */
#include "remote.h"
#include "app_config.h"

static bool     s_armed;
static bool     s_high_gear;
static bool     s_prev_btn1;
static bool     s_prev_btn2;
static uint16_t s_seq;

typedef struct
{
  int32_t velocity;   /* -1000..+1000 */
  int32_t turn;       /* -1000..+1000 */
  int32_t left;       /* -1000..+1000 */
  int32_t right;      /* -1000..+1000 */
} Mix;

static int32_t clamp1000(int32_t v)
{
  if (v >  TROLLEY_SPEED_MAX) return  TROLLEY_SPEED_MAX;
  if (v < -TROLLEY_SPEED_MAX) return -TROLLEY_SPEED_MAX;
  return v;
}

static int32_t abs32(int32_t v)
{
  return (v < 0) ? -v : v;
}

/* Joystick -> wheel demands, before the gear limit. */
static Mix mix(const JoystickState *js)
{
  Mix m;

#if (DRIVE_MODE == DRIVE_MODE_TANK)
  m.left     = js->norm[JOY_AXIS_1Y];
  m.right    = js->norm[JOY_AXIS_2Y];
  m.velocity = (m.left + m.right) / 2;
  m.turn     = (m.left - m.right) / 2;
#else
  int32_t throttle = js->norm[JOY_AXIS_1Y];
#if (DRIVE_MODE == DRIVE_MODE_ARCADE_ONE_STICK)
  int32_t steer = js->norm[JOY_AXIS_1X];
#else
  int32_t steer = js->norm[JOY_AXIS_2X];
#endif
  steer = (steer * STEERING_PERCENT) / 100;

  m.velocity = throttle;
  m.turn     = steer;          /* what the driver asked for (stick right = +) */

#if (REVERSE_STEERING_LIKE_CAR != 0)
  if (throttle < 0)
  {
    steer = -steer;            /* reversing: back of the trolley follows the stick */
  }
#endif

  m.left  = throttle + steer;
  m.right = throttle - steer;

#if (SPIN_ON_SPOT != SPIN_ANY_TIME)
  if (throttle > 0)
  {
    /* driving forward: the inside wheel may slow to 0, never go backwards */
    if (m.left  < 0) m.left  = 0;
    if (m.right < 0) m.right = 0;
  }
  else if (throttle < 0)
  {
    /* driving backward: the inside wheel may slow to 0, never go forwards */
    if (m.left  > 0) m.left  = 0;
    if (m.right > 0) m.right = 0;
  }
#if (SPIN_ON_SPOT == SPIN_NEVER)
  else
  {
    /* speed stick released: no turning on the spot */
    m.left  = 0;
    m.right = 0;
  }
#endif
#endif

  int32_t biggest = abs32(m.left) > abs32(m.right) ? abs32(m.left) : abs32(m.right);
  if (biggest > TROLLEY_SPEED_MAX)
  {
    m.left  = (m.left  * TROLLEY_SPEED_MAX) / biggest;
    m.right = (m.right * TROLLEY_SPEED_MAX) / biggest;
  }
#endif
  return m;
}

static bool sticks_centred(const JoystickState *js)
{
  Mix m = mix(js);
  return (m.left == 0) && (m.right == 0) && (m.velocity == 0) && (m.turn == 0);
}

void Remote_Init(void)
{
  s_armed     = false;
  s_high_gear = (START_IN_HIGH_GEAR != 0);
  s_prev_btn1 = false;
  s_prev_btn2 = false;
  s_seq       = 0u;
}

RemoteEvent Remote_HandleButtons(const JoystickState *js)
{
  RemoteEvent ev = REMOTE_EVENT_NONE;

  /* act on the press (released -> pressed), not while held */
  if (js->btn1 && !s_prev_btn1)
  {
    if (s_armed)
    {
      s_armed = false;
      ev = REMOTE_EVENT_DISARMED;
    }
    else if (sticks_centred(js))
    {
      s_armed = true;
      ev = REMOTE_EVENT_ARMED;
    }
    else
    {
      ev = REMOTE_EVENT_ARM_REFUSED;
    }
  }
  else if (js->btn2 && !s_prev_btn2)
  {
    s_high_gear = !s_high_gear;
    ev = s_high_gear ? REMOTE_EVENT_GEAR_HIGH : REMOTE_EVENT_GEAR_LOW;
  }

  s_prev_btn1 = js->btn1;
  s_prev_btn2 = js->btn2;
  return ev;
}

void Remote_MakeCommand(const JoystickState *js, TrolleyDrive *cmd)
{
  Mix m = mix(js);
  int32_t gear = s_high_gear ? GEAR_HIGH_PERCENT : GEAR_LOW_PERCENT;

  int32_t left  = clamp1000((m.left  * gear) / 100);
  int32_t right = clamp1000((m.right * gear) / 100);

  cmd->seq      = s_seq++;
  cmd->velocity = (int16_t)clamp1000((m.velocity * gear) / 100);
  cmd->turn     = (int16_t)clamp1000((m.turn * gear) / 100);
  Trolley_VelocityToSpeedDir((int16_t)left,  &cmd->left_speed,  &cmd->left_dir);
  Trolley_VelocityToSpeedDir((int16_t)right, &cmd->right_speed, &cmd->right_dir);

  cmd->flags = 0u;
  if (s_armed)     cmd->flags |= TROLLEY_FLAG_ARMED;
  if (js->btn1)    cmd->flags |= TROLLEY_FLAG_BTN1;
  if (js->btn2)    cmd->flags |= TROLLEY_FLAG_BTN2;
  if (s_high_gear) cmd->flags |= TROLLEY_FLAG_GEAR_HIGH;
}

void Remote_Disarm(void)
{
  s_armed = false;
}

bool Remote_IsArmed(void)
{
  return s_armed;
}

bool Remote_IsHighGear(void)
{
  return s_high_gear;
}

const char *Remote_EventText(RemoteEvent ev)
{
  switch (ev)
  {
    case REMOTE_EVENT_ARMED:       return "ARMED - the trolley will follow the sticks";
    case REMOTE_EVENT_DISARMED:    return "DISARMED - motors off";
    case REMOTE_EVENT_ARM_REFUSED: return "NOT armed: release both sticks first, then press joystick 1 button";
    case REMOTE_EVENT_GEAR_LOW:    return "LOW gear";
    case REMOTE_EVENT_GEAR_HIGH:   return "HIGH gear";
    case REMOTE_EVENT_DISARMED_NO_LINK:
      return "link lost: DISARMED (press joystick 1 button to arm again)";
    default:                       return "";
  }
}

const char *Remote_DriveModeName(void)
{
#if (DRIVE_MODE == DRIVE_MODE_TANK)
  return "tank (J1 Y = left wheel, J2 Y = right wheel)";
#elif (DRIVE_MODE == DRIVE_MODE_ARCADE_ONE_STICK)
  return "arcade, one stick (J1 Y = speed, J1 X = steering)";
#else
  return "arcade, two sticks (J1 Y = speed, J2 X = steering)";
#endif
}
