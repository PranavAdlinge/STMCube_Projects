/**
  ******************************************************************************
  * @file    remote.c
  * @brief   One joystick -> drive command. See remote.h.
  *
  *  The trolley has two driven wheels (left and right) and free swivel
  *  wheels at the front, so it steers by giving the two wheels different
  *  speeds ("differential drive").
  *
  *  One-joystick mixing (Remote_MixStick):
  *     throttle = stick forward/back  (Y, -1000..+1000)
  *     steer    = stick left/right    (X) * STEERING_PERCENT
  *     left  wheel = throttle + steer
  *     right wheel = throttle - steer
  *  then:
  *   - reversing with REVERSE_STEERING_LIKE_CAR 1: steer is flipped, so
  *     "back + right" swings the back of the trolley to the right, like a car;
  *   - SPIN_ON_SPOT decides whether a wheel may run against the throttle
  *     (SPIN_ONLY_WHEN_STOPPED: while driving, the inside wheel only slows
  *     down to 0; with the stick fully left / right the wheels turn opposite
  *     ways = turning on the spot);
  *   - if one wheel goes past 1000, both are scaled down together, so the
  *     curve stays the same.
  *  Finally the gear limit (GEAR_LOW_PERCENT / GEAR_HIGH_PERCENT) is applied
  *  and each wheel is sent as speed (0..1000) + direction (FWD / REV / STOP).
  *
  *  Example, LOW gear (40 %), STEERING_PERCENT 60, stick pushed fully:
  *     forward      ->  L +400  R +400       right ->  L +240  R -240
  *     forward+right->  L +400  R +100       back  ->  L -400  R -400
  ******************************************************************************
  */
#include "remote.h"
#include "app_config.h"

static bool     s_armed;
static bool     s_arming_allowed;
static bool     s_high_gear;
static bool     s_prev_arm_button;
static bool     s_prev_gear_button;
static uint16_t s_seq;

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

static int32_t steering(int32_t x)
{
  return (x * STEERING_PERCENT) / 100;
}

/* ------------------------------------------------------------------------ */
void Remote_MixStick(int32_t x, int32_t y, int32_t *left_out, int32_t *right_out)
{
  int32_t throttle = y;
  int32_t steer    = steering(x);

#if (REVERSE_STEERING_LIKE_CAR != 0)
  if (throttle < 0)
  {
    steer = -steer;            /* reversing: the back of the trolley follows the stick */
  }
#endif

  int32_t left  = throttle + steer;
  int32_t right = throttle - steer;

#if (SPIN_ON_SPOT != SPIN_ANY_TIME)
  if (throttle > 0)
  {
    /* driving forward: the inside wheel may slow to 0, never go backwards */
    if (left  < 0) left  = 0;
    if (right < 0) right = 0;
  }
  else if (throttle < 0)
  {
    /* driving backward: the inside wheel may slow to 0, never go forwards */
    if (left  > 0) left  = 0;
    if (right > 0) right = 0;
  }
#if (SPIN_ON_SPOT == SPIN_NEVER)
  else
  {
    /* stick only left / right: no turning on the spot */
    left  = 0;
    right = 0;
  }
#endif
#endif

  /* keep both wheels within +-1000 without changing their ratio */
  int32_t biggest = (abs32(left) > abs32(right)) ? abs32(left) : abs32(right);
  if (biggest > TROLLEY_SPEED_MAX)
  {
    left  = (left  * TROLLEY_SPEED_MAX) / biggest;
    right = (right * TROLLEY_SPEED_MAX) / biggest;
  }

  *left_out  = left;
  *right_out = right;
}

void Remote_Init(void)
{
  s_armed            = false;
  s_arming_allowed   = true;
  s_high_gear        = (START_IN_HIGH_GEAR != 0);
  s_prev_arm_button  = false;
  s_prev_gear_button = false;
  s_seq              = 0u;
}

RemoteEvent Remote_HandleButtons(const JoystickState *js)
{
  RemoteEvent ev = REMOTE_EVENT_NONE;

  /* act on the press (released -> pressed), not while held */
  bool arm_pressed  = js->arm_button  && !s_prev_arm_button;
  bool gear_pressed = js->gear_button && !s_prev_gear_button;
  s_prev_arm_button  = js->arm_button;
  s_prev_gear_button = js->gear_button;

  if (arm_pressed)
  {
    if (!s_armed && !s_arming_allowed)
    {
      ev = REMOTE_EVENT_ARM_BLOCKED;
    }
    else if (!Joystick_IsReleased(js))
    {
      /* pressing the stick down while steering is most likely an accident */
      ev = s_armed ? REMOTE_EVENT_BUTTON_IGNORED : REMOTE_EVENT_ARM_REFUSED;
    }
    else
    {
      s_armed = !s_armed;
      ev = s_armed ? REMOTE_EVENT_ARMED : REMOTE_EVENT_DISARMED;
    }
  }
  else if (gear_pressed)
  {
    s_high_gear = !s_high_gear;
    ev = s_high_gear ? REMOTE_EVENT_GEAR_HIGH : REMOTE_EVENT_GEAR_LOW;
  }
  return ev;
}

void Remote_MakeCommand(const JoystickState *js, TrolleyDrive *cmd)
{
  int32_t x = js->pos[JOY_X];
  int32_t y = js->pos[JOY_Y];
  int32_t left, right;
  Remote_MixStick(x, y, &left, &right);

  int32_t gear = s_high_gear ? GEAR_HIGH_PERCENT : GEAR_LOW_PERCENT;
  left  = clamp1000((left  * gear) / 100);
  right = clamp1000((right * gear) / 100);

  cmd->seq      = s_seq++;
  cmd->velocity = (int16_t)clamp1000((y * gear) / 100);
  cmd->turn     = (int16_t)clamp1000((steering(x) * gear) / 100);
  Trolley_VelocityToSpeedDir((int16_t)left,  &cmd->left_speed,  &cmd->left_dir);
  Trolley_VelocityToSpeedDir((int16_t)right, &cmd->right_speed, &cmd->right_dir);

  cmd->flags = 0u;
  if (s_armed)         cmd->flags |= TROLLEY_FLAG_ARMED;
  if (js->arm_button)  cmd->flags |= TROLLEY_FLAG_BTN1;
  if (js->gear_button) cmd->flags |= TROLLEY_FLAG_BTN2;
  if (s_high_gear)     cmd->flags |= TROLLEY_FLAG_GEAR_HIGH;
}

void Remote_Disarm(void)
{
  s_armed = false;
}

void Remote_AllowArming(bool allowed)
{
  s_arming_allowed = allowed;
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
    case REMOTE_EVENT_ARMED:          return "ARMED - the trolley follows the joystick";
    case REMOTE_EVENT_DISARMED:       return "DISARMED - motors off";
    case REMOTE_EVENT_ARM_REFUSED:    return "NOT armed: let go of the stick first, then press it down";
    case REMOTE_EVENT_BUTTON_IGNORED: return "button ignored while the stick is pushed (let go of the stick to stop, then press to disarm)";
    case REMOTE_EVENT_ARM_BLOCKED:    return "NOT armed: joystick check is on (press j to leave it)";
    case REMOTE_EVENT_GEAR_LOW:       return "LOW gear";
    case REMOTE_EVENT_GEAR_HIGH:      return "HIGH gear";
    case REMOTE_EVENT_DISARMED_NO_LINK:
      return "link lost: DISARMED (let go of the stick and press it down to arm again)";
    default:                          return "";
  }
}
