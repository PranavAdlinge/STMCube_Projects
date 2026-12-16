/**
  ******************************************************************************
  * @file    task4_command_rx.c   (Receiver, TROLLEY_TASK 4)
  * @brief   Task 4 - Joystick -> nRF24L01 integration, receiver side.
  *          The transmitter runs its Task 4.
  *
  *  Receives the DRIVE commands, validates every packet (magic byte, CRC,
  *  value ranges, speed/direction consistency, sequence gaps) and prints
  *  the decoded command next to what the motors WOULD get.
  *  The motors stay OFF in this task (EL = STOP, PWM 0).
  *
  *  Terminal, 5 lines per second, e.g.:
  *   #  1234 V +248 T  -36 | L FWD  212  R FWD  284 | ARMED    LOW  | would drive M1 +212 M2 +284 | rx 50/s lost 0 bad 0
  *  The values must be the same as on the transmitter terminal.
  *  Plus one statistics line every second.
  *
  *  LED: on = commands arriving, fast blink = no commands.
  *  Keys: d = nRF24 registers, s = pause / resume printing, h = help
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 4)

#include "trolley_task.h"
#include "app_config.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "console.h"
#include "nrf24.h"
#include "radio_config.h"
#include "trolley_protocol.h"
#include "command_rx.h"
#include "motor.h"

static bool     s_printing = true;
static uint32_t s_last_print;
static uint32_t s_last_stats;
static bool     s_link_was_ok;
static uint32_t s_total_rx, s_total_lost, s_total_bad;

static void print_help(void)
{
  printf("Left wheel = driver %d, right wheel = driver %d (MOTOR_LEFT_DRIVER in board_config.h)\n",
         MOTOR_LEFT_DRIVER, (MOTOR_LEFT_DRIVER == 1) ? 2 : 1);
  printf("Keys: d = nRF24 registers, s = pause/resume printing, h = help\n\n");
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("RECEIVER", 4, "Command decoding (motors OFF)");
  if (CommandRx_Init())
  {
    printf("[nRF24] OK, listening.\n");
    NRF24_PrintDetails();
  }
  print_help();
  s_last_print = s_last_stats = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  (void)CommandRx_Poll();
  bool link_ok = CommandRx_LinkOk();

  int c = Console_GetChar();
  if ((c == 'd') && CommandRx_RadioOk()) NRF24_PrintDetails();
  if (c == 's') s_printing = !s_printing;
  if ((c == 'h') || (c == '?')) print_help();

  if (link_ok) Board_LED_On();
  else if (((now / 100u) % 2u) == 0u) Board_LED_On();
  else Board_LED_Off();

  if (link_ok != s_link_was_ok)
  {
    s_link_was_ok = link_ok;
    if (link_ok)
    {
      printf(">>> LINK UP\n");
    }
    else
    {
      printf(">>> LINK LOST (no valid command for %u ms) - Task 5 would stop the motors here\n",
             (unsigned)RADIO_LINK_TIMEOUT_MS);
    }
  }

  if (s_printing && link_ok && ((now - s_last_print) >= TASK4_PRINT_PERIOD_MS))
  {
    s_last_print = now;
    const TrolleyDrive *d = CommandRx_Last();
    bool armed = (d->flags & TROLLEY_FLAG_ARMED) != 0u;
    int16_t left  = armed ? Trolley_SpeedDirToVelocity(d->left_speed, d->left_dir) : 0;
    int16_t right = armed ? Trolley_SpeedDirToVelocity(d->right_speed, d->right_dir) : 0;
    int16_t m1 = (MOTOR_LEFT_DRIVER == 1) ? left : right;
    int16_t m2 = (MOTOR_LEFT_DRIVER == 1) ? right : left;

    printf("#%5u V %+5d T %+5d | L %s %4u  R %s %4u | %s %s%s%s | would drive M1 %+5d M2 %+5d\n",
           d->seq, d->velocity, d->turn,
           Trolley_DirName(d->left_dir), d->left_speed,
           Trolley_DirName(d->right_dir), d->right_speed,
           armed ? "ARMED   " : "disarmed",
           (d->flags & TROLLEY_FLAG_GEAR_HIGH) ? "HIGH" : "LOW ",
           (d->flags & TROLLEY_FLAG_BTN1) ? " B1" : "",
           (d->flags & TROLLEY_FLAG_BTN2) ? " B2" : "",
           m1, m2);
  }

  if ((now - s_last_stats) >= 1000u)
  {
    s_last_stats = now;
    CommandRxStats st;
    CommandRx_TakeStats(&st);
    s_total_rx   += st.received;
    s_total_lost += st.lost;
    s_total_bad  += st.bad;
    printf("[stats] rx %2lu/s lost %lu bad %lu strong %lu%s | total rx %lu lost %lu bad %lu | radio restarts %lu\n",
           (unsigned long)st.received, (unsigned long)st.lost, (unsigned long)st.bad,
           (unsigned long)st.strong,
           (st.wrong_type > 0u) ? " (PING packets seen: transmitter runs Task 2?)" : "",
           (unsigned long)s_total_rx, (unsigned long)s_total_lost, (unsigned long)s_total_bad,
           (unsigned long)CommandRx_RadioRestarts());
  }
}

#endif /* TROLLEY_TASK == 4 */
