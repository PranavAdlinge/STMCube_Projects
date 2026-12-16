/**
  ******************************************************************************
  * @file    trolley_app.c   (Trolley_Receiver = the board on the trolley)
  * @brief   The trolley program: drive the two wheel motors from the radio
  *          commands of the remote.
  *
  *  Every main-loop pass does four steps:
  *    1. inputs  : newest radio command (command_rx.c), KEY button, terminal
  *    2. decide  : the trolley state (table below)
  *    3. act     : wheel targets and the EL (run/stop) lines (motor.c ramps
  *                 the real speed and makes direction changes safe)
  *    4. report  : status LED and one terminal line per second
  *
  *  States
  *    NO LINK        no valid command for RADIO_LINK_TIMEOUT_MS (failsafe):
  *                   both wheels ramp to 0, then EL = STOP
  *    disarmed       link OK, the remote is disarmed: wheels stopped
  *    release stick  link OK and armed, but the trolley waits for one
  *                   "stick released" command first (after power-up or a
  *                   failsafe, REQUIRE_NEUTRAL_AFTER_LINK_LOSS)
  *    DRIVING        link OK and armed: the wheels follow the remote
  *    LOCAL STOP     KEY button (or space / x in the terminal) pressed:
  *                   motors off at once; press again to release
  *
  *  LED: solid = DRIVING, slow blink = disarmed / release stick,
  *       fast blink = NO LINK, short flash every 2 s = LOCAL STOP.
  *
  *  Terminal keys: v = verbose (5 lines/s), d = nRF24 registers,
  *                 space / x = LOCAL STOP on/off, h = help
  ******************************************************************************
  */
#include "app.h"
#include "app_config.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "board_key.h"
#include "console.h"
#include "nrf24.h"
#include "radio_config.h"
#include "trolley_protocol.h"
#include "command_rx.h"
#include "motor.h"

typedef enum
{
  STATE_NO_LINK = 0,
  STATE_DISARMED,
  STATE_WAIT_NEUTRAL,
  STATE_DRIVING,
  STATE_LOCAL_STOP
} TrolleyState;

static TrolleyState s_state = STATE_NO_LINK;
static bool     s_local_stop;
static bool     s_need_neutral = (REQUIRE_NEUTRAL_AFTER_LINK_LOSS != 0);  /* also at power-up */
static bool     s_verbose;
static uint32_t s_last_print;
static uint32_t s_failsafe_count;

static const char *state_name(TrolleyState s)
{
  switch (s)
  {
    case STATE_NO_LINK:      return "NO LINK (failsafe)";
    case STATE_DISARMED:     return "disarmed";
    case STATE_WAIT_NEUTRAL: return "release stick";
    case STATE_DRIVING:      return "DRIVING";
    case STATE_LOCAL_STOP:   return "LOCAL STOP";
    default:                 return "?";
  }
}

static void print_help(void)
{
  printf("Left wheel = driver %d. Max speed %d %%. Failsafe after %d ms without a command.\n",
         MOTOR_LEFT_DRIVER, MOTOR_MAX_SPEED_PERCENT, RADIO_LINK_TIMEOUT_MS);
  printf("Keys: v = verbose, d = nRF24 registers, space/x = LOCAL STOP on/off, h = help\n");
  printf("KEY button on this board = LOCAL STOP on/off.\n\n");
}

static void print_wiring(void)
{
  printf("Driver 1: EL %s  Z/F %s  Signal %s  VR %s  (direction invert %d)\n",
         BOARD_PIN_NAME(MOTOR1_EL), BOARD_PIN_NAME(MOTOR1_DIR), BOARD_PIN_NAME(MOTOR1_SIG),
         MOTOR1_VR_PIN_TEXT, MOTOR1_DIR_INVERT);
  printf("Driver 2: EL %s  Z/F %s  Signal %s  VR %s  (direction invert %d)\n",
         BOARD_PIN_NAME(MOTOR2_EL), BOARD_PIN_NAME(MOTOR2_DIR), BOARD_PIN_NAME(MOTOR2_SIG),
         MOTOR2_VR_PIN_TEXT, MOTOR2_DIR_INVERT);
  printf("Motor: %d Signal pulses per wheel turn, wheel %d mm. Ramp +%d/-%d per mille/s, "
         "reverse wait %d ms.\n",
         MOTOR_SIGNAL_PULSES_PER_REV, WHEEL_DIAMETER_MM, MOTOR_ACCEL_PER_S, MOTOR_DECEL_PER_S,
         MOTOR_REVERSE_DELAY_MS);
}

static void toggle_local_stop(const char *source)
{
  s_local_stop = !s_local_stop;
  if (s_local_stop)
  {
    Motor_EmergencyStop();
    printf(">>> LOCAL STOP by %s - motors off. Press again to release.\n", source);
  }
  else
  {
    s_need_neutral = (REQUIRE_NEUTRAL_AFTER_LINK_LOSS != 0);
    printf(">>> LOCAL STOP released by %s%s\n", source,
           s_need_neutral ? " - release the stick to drive again" : "");
  }
}

/* Step 2: the new state from the link, the command and the local stop. */
static TrolleyState decide_state(bool link_ok, const TrolleyDrive *cmd)
{
  if (s_local_stop)
  {
    return STATE_LOCAL_STOP;
  }
  if (!link_ok)
  {
    if ((s_state == STATE_DRIVING) || (s_state == STATE_WAIT_NEUTRAL) || (s_state == STATE_DISARMED))
    {
      s_failsafe_count++;
      s_need_neutral = (REQUIRE_NEUTRAL_AFTER_LINK_LOSS != 0);
    }
    return STATE_NO_LINK;
  }

  bool armed   = (cmd->flags & TROLLEY_FLAG_ARMED) != 0u;
  bool neutral = (cmd->left_speed == 0u) && (cmd->right_speed == 0u);
  if (s_need_neutral && (!armed || neutral))
  {
    s_need_neutral = false;
  }
  if (!armed)          return STATE_DISARMED;
  if (s_need_neutral)  return STATE_WAIT_NEUTRAL;
  return STATE_DRIVING;
}

/* Step 3: wheel targets and EL lines. */
static void drive_motors(const TrolleyDrive *cmd)
{
  if (s_state == STATE_DRIVING)
  {
    Motor_SetTarget(MOTOR_LEFT,  Trolley_SpeedDirToVelocity(cmd->left_speed,  cmd->left_dir));
    Motor_SetTarget(MOTOR_RIGHT, Trolley_SpeedDirToVelocity(cmd->right_speed, cmd->right_dir));
  }
  else
  {
    Motor_StopAll();   /* ramp down (LOCAL STOP has already cut the outputs) */
  }

  /* EL = RUN while driving, and while a motor is still ramping down, so the
     stop is controlled; EL = STOP as soon as its output is 0. */
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    MotorId m = (MotorId)i;
    bool run = !s_local_stop && ((s_state == STATE_DRIVING) || (Motor_GetOutput(m) != 0));
    if (run != Motor_IsEnabled(m))
    {
      Motor_SetEnabled(m, run);
    }
  }
  Motor_Update();
}

static void update_led(uint32_t now)
{
  bool on;
  switch (s_state)
  {
    case STATE_DRIVING:      on = true; break;
    case STATE_DISARMED:
    case STATE_WAIT_NEUTRAL: on = ((now / 500u) % 2u) == 0u; break;
    case STATE_LOCAL_STOP:   on = (now % 2000u) < 100u; break;
    default:                 on = ((now / 100u) % 2u) == 0u; break;
  }
  if (on) Board_LED_On(); else Board_LED_Off();
}

/* One wheel for the status line: "+400 160 rpm  7.5 km/h". */
static void print_wheel(const char *name, MotorId m)
{
  uint32_t kmh10 = Motor_GetSpeedKmh10(m);
  printf("%s %+5d %3lu rpm %2lu.%lu km/h", name, Motor_GetOutput(m),
         (unsigned long)Motor_GetRpm(m), (unsigned long)(kmh10 / 10u), (unsigned long)(kmh10 % 10u));
}

static void report(uint32_t now, const TrolleyDrive *cmd)
{
  uint32_t period = s_verbose ? VERBOSE_PRINT_PERIOD_MS : STATUS_PRINT_PERIOD_MS;
  if ((now - s_last_print) < period)
  {
    return;
  }
  s_last_print = now;

  if (s_verbose)
  {
    printf("#%5u L %+5d->%+5d (pulses %lu)  R %+5d->%+5d (pulses %lu) | %s\n",
           cmd->seq,
           Motor_GetTarget(MOTOR_LEFT), Motor_GetOutput(MOTOR_LEFT),
           (unsigned long)Motor_GetPulseCount(MOTOR_LEFT),
           Motor_GetTarget(MOTOR_RIGHT), Motor_GetOutput(MOTOR_RIGHT),
           (unsigned long)Motor_GetPulseCount(MOTOR_RIGHT),
           state_name(s_state));
    return;
  }

  CommandRxStats st;
  CommandRx_TakeStats(&st);
  printf("[trolley] %-18s | rx %2lu/s lost %lu bad %lu | ",
         state_name(s_state), (unsigned long)st.received, (unsigned long)st.lost,
         (unsigned long)st.bad);
  print_wheel("L", MOTOR_LEFT);
  printf("  ");
  print_wheel("R", MOTOR_RIGHT);
  printf(" | EL %s/%s | failsafes %lu radio restarts %lu\n",
         Motor_IsEnabled(MOTOR_LEFT) ? "RUN" : "STOP", Motor_IsEnabled(MOTOR_RIGHT) ? "RUN" : "STOP",
         (unsigned long)s_failsafe_count, (unsigned long)CommandRx_RadioRestarts());
}

/* ------------------------------------------------------------------------ */
void App_Init(void)
{
  Console_Init();
  Console_PrintBanner("TROLLEY BOARD (Trolley_Receiver)");
  Board_Key_Init();
  print_wiring();
  if (CommandRx_Init())
  {
    printf("[nRF24] OK, channel %d, %d kbps - waiting for the remote.\n",
           RADIO_CHANNEL, RADIO_DATA_RATE_KBPS);
  }
  print_help();
  s_last_print = HAL_GetTick();
}

void App_Loop(void)
{
  uint32_t now = HAL_GetTick();

  /* 1. inputs */
  (void)CommandRx_Poll();
  bool link_ok = CommandRx_LinkOk();
  const TrolleyDrive *cmd = CommandRx_Last();

  if (Board_Key_WasPressed())
  {
    toggle_local_stop("KEY button");
  }
  int c = Console_GetChar();
  if ((c == ' ') || (c == 'x')) toggle_local_stop("terminal");
  if (c == 'v') s_verbose = !s_verbose;
  if ((c == 'd') && CommandRx_RadioOk()) NRF24_PrintDetails();
  if ((c == 'h') || (c == '?')) print_help();

  /* 2. decide */
  TrolleyState prev = s_state;
  s_state = decide_state(link_ok, cmd);
  if (s_state != prev)
  {
    printf(">>> %s -> %s\n", state_name(prev), state_name(s_state));
  }

  /* 3. act */
  drive_motors(cmd);

  /* 4. report */
  update_led(now);
  report(now, cmd);
}
