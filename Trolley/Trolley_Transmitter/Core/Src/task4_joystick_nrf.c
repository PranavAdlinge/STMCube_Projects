/**
  ******************************************************************************
  * @file    task4_joystick_nrf.c   (Transmitter, TROLLEY_TASK 4)
  * @brief   Task 4 - Joystick -> nRF24L01 integration, transmitter side.
  *          The receiver runs its Task 4 (decodes and prints, motors OFF).
  *
  *  50 times per second (command_tx.c):
  *    joysticks -> velocity (forward/back), turn (left/right)
  *              -> left / right wheel speed (0..1000) + direction (FWD/REV/STOP)
  *              -> 16-byte DRIVE packet with CRC -> nRF24 (with ACK)
  *  Steering, gears and arming: remote.c, settings in app_config.h.
  *
  *  Terminal, 5 lines per second, e.g.:
  *   #  1234 J1y +620 J2x -150 | V +248 T  -36 | L FWD  212  R FWD  284 | ARMED   LOW  | link 100% r0.0
  *  Compare these values with what the receiver prints: they must be equal.
  *
  *  Buttons: joystick 1 = ARM / DISARM (sticks released), joystick 2 = gear.
  *  LED: on = link OK, off = no ACK from the receiver.
  *  Keys: d = nRF24 registers, s = pause / resume printing, h = help
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 4)

#include "trolley_task.h"
#include "app_config.h"
#include "main.h"
#include "board_led.h"
#include "console.h"
#include "nrf24.h"
#include "command_tx.h"

static bool     s_printing = true;
static uint32_t s_last_print;
static uint32_t s_last_stats;
static uint32_t s_link_pct;          /* % of commands confirmed, last second */
static uint32_t s_retries_x10;       /* average retries x 10, last second    */

static void print_help(void)
{
  printf("Drive mode: %s\n", Remote_DriveModeName());
  printf("Joystick 1 button: ARM / DISARM (release both sticks first). Joystick 2 button: gear.\n");
  printf("Keys: d = nRF24 registers, s = pause/resume printing, h = help\n\n");
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("TRANSMITTER", 4, "Joystick -> nRF24 commands");

  if (CommandTx_Init())
  {
    NRF24_PrintDetails();
  }
  else
  {
    printf("nRF24 not found: commands are still worked out and printed, but not sent.\n");
  }
  printf("Joystick centre %s.\n", Joystick_CentreWasMeasured() ? "measured at start-up" : "from board_config.h");
  print_help();
  s_last_print = s_last_stats = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  int c = Console_GetChar();
  if ((c == 'd') && CommandTx_RadioOk()) NRF24_PrintDetails();
  if (c == 's') s_printing = !s_printing;
  if ((c == 'h') || (c == '?')) print_help();

  bool link_ok = CommandTx_LinkOk();
  if (link_ok) Board_LED_On(); else Board_LED_Off();

  /* link quality over the last second */
  if ((now - s_last_stats) >= 1000u)
  {
    s_last_stats = now;
    CommandTxStats st;
    CommandTx_TakeStats(&st);
    s_link_pct    = (st.sent  > 0u) ? (st.acked * 100u) / st.sent : 0u;
    s_retries_x10 = (st.acked > 0u) ? (st.retries * 10u) / st.acked : 0u;
  }

  CommandTxCycle cy;
  if (!CommandTx_Update(&cy))
  {
    return;                  /* not time for the next command yet */
  }
  if (cy.event != REMOTE_EVENT_NONE)
  {
    printf(">>> %s\n", Remote_EventText(cy.event));
  }

  if (s_printing && ((now - s_last_print) >= TASK4_PRINT_PERIOD_MS))
  {
    s_last_print = now;
    const TrolleyDrive *d = &cy.cmd;
    printf("#%5u J1y %+5d J2x %+5d | V %+5d T %+5d | L %s %4u  R %s %4u | %s %s | link %3lu%% r%lu.%lu%s\n",
           d->seq, cy.sticks.norm[JOY_AXIS_1Y], cy.sticks.norm[JOY_AXIS_2X],
           d->velocity, d->turn,
           Trolley_DirName(d->left_dir), d->left_speed,
           Trolley_DirName(d->right_dir), d->right_speed,
           (d->flags & TROLLEY_FLAG_ARMED) ? "ARMED   " : "disarmed",
           (d->flags & TROLLEY_FLAG_GEAR_HIGH) ? "HIGH" : "LOW ",
           (unsigned long)s_link_pct, (unsigned long)(s_retries_x10 / 10u),
           (unsigned long)(s_retries_x10 % 10u),
           link_ok ? "" : "  NO LINK");
  }
}

#endif /* TROLLEY_TASK == 4 */
