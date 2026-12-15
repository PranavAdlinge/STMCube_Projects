/**
  ******************************************************************************
  * @file    task4_joystick_nrf.c   (Transmitter, TROLLEY_TASK 4)
  * @brief   Task 4 - Joystick -> nRF24L01 integration, transmitter side.
  *          The receiver runs its Task 4 (decodes and prints, motors OFF).
  *
  *  Every RADIO_SEND_PERIOD_MS (20 ms = 50 per s):
  *    joysticks -> velocity (forward/back), turn (left/right)
  *              -> left / right wheel speed (0..1000) + direction (FWD/REV/STOP)
  *              -> 16-byte DRIVE packet with CRC -> nRF24 (with ACK)
  *  Mixing, gears and arming: remote.c, settings in app_config.h.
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
#include "app_config.h"
#if (TROLLEY_TASK == 4)

#include "trolley_task.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "console.h"
#include "joystick.h"
#include "remote.h"
#include "nrf24.h"
#include "radio_config.h"
#include "trolley_protocol.h"

static bool     s_radio_ok;
static bool     s_printing = true;
static uint32_t s_last_send;
static uint32_t s_last_print;
static uint32_t s_last_ack;
static uint32_t s_window_sent, s_window_ok, s_window_retries;
static uint8_t  s_link_pct;
static uint8_t  s_retries_x10;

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
  Joystick_Init();
  Remote_Init();
  printf("Joystick centre %s.\n", Joystick_CentreWasMeasured() ? "measured at start-up" : "from board_config.h");

  s_radio_ok = NRF24_Init();
  if (s_radio_ok)
  {
    NRF24_StartTxMode();
    NRF24_PrintDetails();
  }
  else
  {
    printf("nRF24 not found: commands are still computed and printed, but not sent.\n");
  }
  print_help();
  s_last_send = s_last_print = s_last_ack = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  int c = Console_GetChar();
  if ((c == 'd') && s_radio_ok) NRF24_PrintDetails();
  if (c == 's') s_printing = !s_printing;
  if ((c == 'h') || (c == '?')) print_help();

  if ((now - s_last_send) < RADIO_SEND_PERIOD_MS)
  {
    return;
  }
  s_last_send = now;

  /* 1. read the sticks and buttons */
  JoystickState js;
  Joystick_Read(&js);
  RemoteEvent ev = Remote_HandleButtons(&js);
  if (ev != REMOTE_EVENT_NONE)
  {
    printf(">>> %s\n", Remote_EventText(ev));
  }

  /* 2. convert to a drive command and encode it */
  TrolleyDrive cmd;
  Remote_MakeCommand(&js, &cmd);
  uint8_t pkt[TROLLEY_PKT_SIZE];
  Trolley_EncodeDrive(&cmd, pkt);

  /* 3. send it */
  if (s_radio_ok)
  {
    uint8_t retries = 0u;
    s_window_sent++;
    if (NRF24_Send(pkt, &retries) == NRF24_TX_OK)
    {
      s_window_ok++;
      s_window_retries += retries;
      s_last_ack = now;
    }
  }
  if (s_window_sent >= 50u)          /* link quality over the last second */
  {
    s_link_pct    = (uint8_t)((s_window_ok * 100u) / s_window_sent);
    s_retries_x10 = (uint8_t)((s_window_ok > 0u) ? (s_window_retries * 10u) / s_window_ok : 0u);
    s_window_sent = s_window_ok = s_window_retries = 0u;
  }

  bool link_ok = s_radio_ok && ((now - s_last_ack) < RADIO_LINK_TIMEOUT_MS);
  if (link_ok) Board_LED_On(); else Board_LED_Off();

#if (DISARM_ON_LINK_LOSS_MS > 0)
  if (Remote_IsArmed() && ((now - s_last_ack) > DISARM_ON_LINK_LOSS_MS))
  {
    Remote_Disarm();
    printf(">>> link lost for %u ms: DISARMED\n", (unsigned)DISARM_ON_LINK_LOSS_MS);
  }
#endif

  /* 4. show what was sent */
  if (s_printing && ((now - s_last_print) >= TASK4_PRINT_PERIOD_MS))
  {
    s_last_print = now;
    printf("#%5u J1y %+5d J2x %+5d | V %+5d T %+5d | L %s %4u  R %s %4u | %s %s | link %3u%% r%u.%u%s\n",
           cmd.seq, js.norm[JOY_AXIS_1Y], js.norm[JOY_AXIS_2X],
           cmd.velocity, cmd.turn,
           Trolley_DirName(cmd.left_dir), cmd.left_speed,
           Trolley_DirName(cmd.right_dir), cmd.right_speed,
           (cmd.flags & TROLLEY_FLAG_ARMED) ? "ARMED   " : "disarmed",
           (cmd.flags & TROLLEY_FLAG_GEAR_HIGH) ? "HIGH" : "LOW ",
           s_link_pct, s_retries_x10 / 10u, s_retries_x10 % 10u,
           link_ok ? "" : "  NO LINK");
  }
}

#endif /* TROLLEY_TASK == 4 */
