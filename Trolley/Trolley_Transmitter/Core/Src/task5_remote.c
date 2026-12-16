/**
  ******************************************************************************
  * @file    task5_remote.c   (Transmitter, TROLLEY_TASK 5)
  * @brief   Task 5 - Complete system: final remote-control firmware.
  *          The receiver runs its Task 5 and drives the motors.
  *
  *  Same command path as Task 4 (command_tx.c: joysticks -> drive command
  *  -> nRF24, 50 per second) with less terminal output and an LED that
  *  shows the state:
  *     LED solid ON        ARMED, link OK - the trolley follows the sticks
  *     LED slow blink 1 Hz DISARMED, link OK - press joystick 1 button to arm
  *     LED fast blink 5 Hz NO LINK (receiver off / out of range / module)
  *
  *  Safety:
  *   - starts DISARMED; arming only with both sticks released
  *   - disarms itself after DISARM_ON_LINK_LOSS_MS without ACK
  *   - the receiver stops the motors on its own after RADIO_LINK_TIMEOUT_MS
  *     without a valid packet
  *
  *  Terminal: one status line per second (link quality, gear, armed state).
  *  Keys: d = nRF24 registers, v = verbose (5 lines per second) on/off, h = help
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 5)

#include "trolley_task.h"
#include "app_config.h"
#include "main.h"
#include "board_led.h"
#include "console.h"
#include "nrf24.h"
#include "radio_config.h"
#include "command_tx.h"

#define VERBOSE_PRINT_PERIOD_MS  200u

static bool     s_verbose;
static uint32_t s_last_print;

static void print_help(void)
{
  printf("Drive mode: %s. Gears: low %d%%, high %d%%.\n",
         Remote_DriveModeName(), GEAR_LOW_PERCENT, GEAR_HIGH_PERCENT);
  printf("Joystick 1 button: ARM / DISARM (release both sticks first). Joystick 2 button: gear.\n");
  printf("Keys: d = nRF24 registers, v = verbose on/off, h = help\n\n");
}

static void update_led(uint32_t now, bool link_ok)
{
  bool on;
  if (!link_ok)              on = ((now / 100u) % 2u) == 0u;   /* fast blink 5 Hz */
  else if (Remote_IsArmed()) on = true;                        /* solid           */
  else                       on = ((now / 500u) % 2u) == 0u;   /* slow blink 1 Hz */

  if (on) Board_LED_On(); else Board_LED_Off();
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("TRANSMITTER", 5, "Complete system (remote)");
  if (CommandTx_Init())
  {
    printf("[nRF24] OK, channel %d, %d kbps, %d dBm\n",
           RADIO_CHANNEL, RADIO_DATA_RATE_KBPS, RADIO_PA_LEVEL_DBM);
  }
  print_help();
  s_last_print = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  int c = Console_GetChar();
  if ((c == 'd') && CommandTx_RadioOk()) NRF24_PrintDetails();
  if (c == 'v') s_verbose = !s_verbose;
  if ((c == 'h') || (c == '?')) print_help();

  bool link_ok = CommandTx_LinkOk();
  update_led(now, link_ok);

  CommandTxCycle cy;
  if (!CommandTx_Update(&cy))
  {
    return;                  /* not time for the next command yet */
  }
  if (cy.event != REMOTE_EVENT_NONE)
  {
    printf(">>> %s\n", Remote_EventText(cy.event));
  }

  const TrolleyDrive *d = &cy.cmd;
  uint32_t period = s_verbose ? VERBOSE_PRINT_PERIOD_MS : TASK5_PRINT_PERIOD_MS;
  if ((now - s_last_print) < period)
  {
    return;
  }
  s_last_print = now;

  if (s_verbose)
  {
    printf("#%5u V %+5d T %+5d | L %s %4u  R %s %4u | %s\n",
           d->seq, d->velocity, d->turn,
           Trolley_DirName(d->left_dir), d->left_speed,
           Trolley_DirName(d->right_dir), d->right_speed,
           Remote_IsArmed() ? "ARMED" : "disarmed");
  }
  else
  {
    CommandTxStats st;
    CommandTx_TakeStats(&st);
    uint32_t pct   = (st.sent  > 0u) ? (st.acked * 100u) / st.sent : 0u;
    uint32_t r_x10 = (st.acked > 0u) ? (st.retries * 10u) / st.acked : 0u;
    printf("[remote] %-8s %s gear | link %s %3lu%% (retries %lu.%lu) | V %+5d T %+5d\n",
           Remote_IsArmed() ? "ARMED" : "disarmed",
           Remote_IsHighGear() ? "HIGH" : "LOW ",
           !CommandTx_RadioOk() ? "NO MODULE" : (link_ok ? "OK  " : "LOST"),
           (unsigned long)pct, (unsigned long)(r_x10 / 10u), (unsigned long)(r_x10 % 10u),
           d->velocity, d->turn);
  }
}

#endif /* TROLLEY_TASK == 5 */
