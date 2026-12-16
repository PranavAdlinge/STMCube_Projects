/**
  ******************************************************************************
  * @file    task5_trolley.c   (Receiver, TROLLEY_TASK 5)
  * @brief   Task 5 - Complete system: wireless speed and direction control.
  *          The transmitter runs its Task 5.
  *
  *  Each valid DRIVE command (50 per second) sets the target speed of the
  *  left and right wheel. motor.c ramps the real speed there (accel / decel
  *  limits, safe direction change through 0).
  *
  *  Safety
  *   - motors only run while the remote is ARMED
  *   - FAILSAFE: no valid command for RADIO_LINK_TIMEOUT_MS -> both motors
  *     ramp to 0 and EL = STOP. With REQUIRE_NEUTRAL_AFTER_LINK_LOSS the
  *     trolley drives again only after a "sticks released" (or disarmed)
  *     command, so it does not jump when the link comes back.
  *   - KEY button on the receiver board or space / x in the terminal:
  *     local STOP (latched) - press again to release.
  *   - the radio is restarted automatically if a voltage dip resets it.
  *
  *  LED: solid = driving (armed, link OK), slow blink = link OK but disarmed,
  *       fast blink = no link (failsafe), short flash every 2 s = local STOP.
  *
  *  Terminal: one status line per second. Keys: v = verbose (5 lines/s),
  *  d = nRF24 registers, space / x = local STOP on/off, h = help
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 5)

#include "trolley_task.h"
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

#define VERBOSE_PRINT_PERIOD_MS  200u

typedef enum
{
  STATE_NO_LINK = 0,     /* never received / failsafe          */
  STATE_DISARMED,        /* link OK, remote disarmed           */
  STATE_WAIT_NEUTRAL,    /* link back after loss, sticks not released yet */
  STATE_DRIVING,         /* link OK, armed                     */
  STATE_LOCAL_STOP       /* KEY / terminal stop latched        */
} TrolleyState;

static TrolleyState s_state = STATE_NO_LINK;
static bool     s_local_stop;
static bool     s_need_neutral = (REQUIRE_NEUTRAL_AFTER_LINK_LOSS != 0);  /* also at power-up */
static bool     s_verbose;
static uint32_t s_last_print;
static uint32_t s_failsafe_count;
static uint32_t s_total_lost;

static const char *state_name(TrolleyState s)
{
  switch (s)
  {
    case STATE_NO_LINK:      return "NO LINK (failsafe)";
    case STATE_DISARMED:     return "disarmed";
    case STATE_WAIT_NEUTRAL: return "release sticks";
    case STATE_DRIVING:      return "DRIVING";
    case STATE_LOCAL_STOP:   return "LOCAL STOP";
    default:                 return "?";
  }
}

static void print_help(void)
{
  printf("Left wheel = driver %d. Max speed %d %%. Failsafe after %d ms without a command.\n",
         MOTOR_LEFT_DRIVER, MOTOR_MAX_SPEED_PERCENT, RADIO_LINK_TIMEOUT_MS);
  printf("Keys: v = verbose, d = nRF24 registers, space/x = local STOP on/off, h = help\n");
  printf("KEY button on this board = local STOP on/off.\n\n");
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
    printf(">>> local stop released by %s%s\n", source,
           s_need_neutral ? " - release the sticks to drive again" : "");
  }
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

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("RECEIVER", 5, "Complete system (trolley)");
  Board_Key_Init();
  if (CommandRx_Init())
  {
    printf("[nRF24] OK, channel %d, %d kbps - waiting for the remote.\n",
           RADIO_CHANNEL, RADIO_DATA_RATE_KBPS);
  }
  print_help();
  s_last_print = HAL_GetTick();
}

void Task_Loop(void)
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
  if (s_local_stop)
  {
    s_state = STATE_LOCAL_STOP;
  }
  else if (!link_ok)
  {
    if ((s_state == STATE_DRIVING) || (s_state == STATE_WAIT_NEUTRAL) || (s_state == STATE_DISARMED))
    {
      s_failsafe_count++;
      s_need_neutral = (REQUIRE_NEUTRAL_AFTER_LINK_LOSS != 0);
    }
    s_state = STATE_NO_LINK;
  }
  else
  {
    bool armed   = (cmd->flags & TROLLEY_FLAG_ARMED) != 0u;
    bool neutral = (cmd->left_speed == 0u) && (cmd->right_speed == 0u);
    if (s_need_neutral && (!armed || neutral))
    {
      s_need_neutral = false;
    }
    if (!armed)               s_state = STATE_DISARMED;
    else if (s_need_neutral)  s_state = STATE_WAIT_NEUTRAL;
    else                      s_state = STATE_DRIVING;
  }

  if (s_state != prev)
  {
    printf(">>> %s -> %s\n", state_name(prev), state_name(s_state));
  }

  /* 3. act */
  if (s_state == STATE_DRIVING)
  {
    int16_t left  = Trolley_SpeedDirToVelocity(cmd->left_speed, cmd->left_dir);
    int16_t right = Trolley_SpeedDirToVelocity(cmd->right_speed, cmd->right_dir);
    Motor_SetTarget(MOTOR_LEFT, left);
    Motor_SetTarget(MOTOR_RIGHT, right);
  }
  else
  {
    Motor_StopAll();   /* ramp down (local stop already cut the outputs) */
  }

  /* EL = RUN while driving, and while a motor is still ramping down, so the
     stop is controlled; EL = STOP as soon as both outputs reach 0. */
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
  update_led(now);

  /* 4. report */
  uint32_t period = s_verbose ? VERBOSE_PRINT_PERIOD_MS : TASK5_PRINT_PERIOD_MS;
  if ((now - s_last_print) >= period)
  {
    s_last_print = now;
    if (s_verbose)
    {
      printf("#%5u L %+5d->%+5d R %+5d->%+5d | %s\n",
             cmd->seq,
             Motor_GetTarget(MOTOR_LEFT), Motor_GetOutput(MOTOR_LEFT),
             Motor_GetTarget(MOTOR_RIGHT), Motor_GetOutput(MOTOR_RIGHT),
             state_name(s_state));
    }
    else
    {
      CommandRxStats st;
      CommandRx_TakeStats(&st);
      s_total_lost += st.lost;
      printf("[trolley] %-18s | rx %2lu/s lost %lu bad %lu | L %+5d (%3lu rpm) R %+5d (%3lu rpm) | EL %s/%s | failsafes %lu radio restarts %lu\n",
             state_name(s_state),
             (unsigned long)st.received, (unsigned long)st.lost, (unsigned long)st.bad,
             Motor_GetOutput(MOTOR_LEFT), (unsigned long)Motor_GetRpm(MOTOR_LEFT),
             Motor_GetOutput(MOTOR_RIGHT), (unsigned long)Motor_GetRpm(MOTOR_RIGHT),
             Motor_IsEnabled(MOTOR_1) ? "RUN" : "STOP", Motor_IsEnabled(MOTOR_2) ? "RUN" : "STOP",
             (unsigned long)s_failsafe_count, (unsigned long)CommandRx_RadioRestarts());
    }
  }
}

#endif /* TROLLEY_TASK == 5 */
