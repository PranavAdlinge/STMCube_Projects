/**
  ******************************************************************************
  * @file    task5_remote.c   (Transmitter, TROLLEY_TASK 5)
  * @brief   Task 5 - Complete system: final remote-control firmware.
  *          The receiver runs its Task 5 and drives the motors.
  *
  *  Same command path as Task 4 (joysticks -> drive command -> nRF24, 50 per
  *  second) with less terminal output and an LED that shows the state:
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
  *  Keys: d = nRF24 registers, v = verbose (Task 4 style) on/off, h = help
  ******************************************************************************
  */
#include "app_config.h"
#if (TROLLEY_TASK == 5)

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

#define VERBOSE_PRINT_PERIOD_MS  200u

static bool     s_radio_ok;
static bool     s_verbose;
static uint32_t s_last_send;
static uint32_t s_last_print;
static uint32_t s_last_ack;
static uint32_t s_last_radio_retry;
static uint32_t s_sent, s_ok, s_retries;
static TrolleyDrive s_cmd;

static void print_help(void)
{
  printf("Drive mode: %s. Gears: low %d%%, high %d%%.\n",
         Remote_DriveModeName(), GEAR_LOW_PERCENT, GEAR_HIGH_PERCENT);
  printf("Joystick 1 button: ARM / DISARM (release both sticks first). Joystick 2 button: gear.\n");
  printf("Keys: d = nRF24 registers, v = verbose on/off, h = help\n\n");
}

static void update_led(uint32_t now, bool link_ok)
{
  if (!link_ok)
  {
    if (((now / 100u) % 2u) == 0u) Board_LED_On(); else Board_LED_Off();   /* 5 Hz */
  }
  else if (Remote_IsArmed())
  {
    Board_LED_On();
  }
  else
  {
    if (((now / 500u) % 2u) == 0u) Board_LED_On(); else Board_LED_Off();   /* 1 Hz */
  }
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("TRANSMITTER", 5, "Complete system (remote)");
  Joystick_Init();
  Remote_Init();
  s_radio_ok = NRF24_Init();
  if (s_radio_ok)
  {
    NRF24_StartTxMode();
    printf("[nRF24] OK, channel %d, %d kbps, %d dBm\n",
           RADIO_CHANNEL, RADIO_DATA_RATE_KBPS, RADIO_PA_LEVEL_DBM);
  }
  print_help();
  s_last_send = s_last_print = s_last_ack = s_last_radio_retry = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  int c = Console_GetChar();
  if ((c == 'd') && s_radio_ok) NRF24_PrintDetails();
  if (c == 'v') s_verbose = !s_verbose;
  if ((c == 'h') || (c == '?')) print_help();

  /* radio missing: try again every 2 s (loose wire, module re-plugged) */
  if (!s_radio_ok && ((now - s_last_radio_retry) >= 2000u))
  {
    s_last_radio_retry = now;
    s_radio_ok = NRF24_Init();
    if (s_radio_ok) NRF24_StartTxMode();
  }

  bool link_ok = s_radio_ok && ((now - s_last_ack) < RADIO_LINK_TIMEOUT_MS);
  update_led(now, link_ok);

  if ((now - s_last_send) < RADIO_SEND_PERIOD_MS)
  {
    return;
  }
  s_last_send = now;

  JoystickState js;
  Joystick_Read(&js);
  RemoteEvent ev = Remote_HandleButtons(&js);
  if (ev != REMOTE_EVENT_NONE)
  {
    printf(">>> %s\n", Remote_EventText(ev));
  }

  Remote_MakeCommand(&js, &s_cmd);
  uint8_t pkt[TROLLEY_PKT_SIZE];
  Trolley_EncodeDrive(&s_cmd, pkt);

  if (s_radio_ok)
  {
    uint8_t retries = 0u;
    NRF24_TxResult r = NRF24_Send(pkt, &retries);
    s_sent++;
    if (r == NRF24_TX_OK)
    {
      s_ok++;
      s_retries += retries;
      s_last_ack = now;
    }
    else if (r == NRF24_TX_TIMEOUT)
    {
      printf("[nRF24] module not answering - will retry\n");
      s_radio_ok = false;
    }
  }

#if (DISARM_ON_LINK_LOSS_MS > 0)
  if (Remote_IsArmed() && ((now - s_last_ack) > DISARM_ON_LINK_LOSS_MS))
  {
    Remote_Disarm();
    printf(">>> link lost: DISARMED (press joystick 1 button to arm again)\n");
  }
#endif

  if (s_verbose && ((now - s_last_print) >= VERBOSE_PRINT_PERIOD_MS))
  {
    s_last_print = now;
    printf("#%5u V %+5d T %+5d | L %s %4u  R %s %4u | %s\n",
           s_cmd.seq, s_cmd.velocity, s_cmd.turn,
           Trolley_DirName(s_cmd.left_dir), s_cmd.left_speed,
           Trolley_DirName(s_cmd.right_dir), s_cmd.right_speed,
           Remote_IsArmed() ? "ARMED" : "disarmed");
  }
  else if (!s_verbose && ((now - s_last_print) >= TASK5_PRINT_PERIOD_MS))
  {
    s_last_print = now;
    uint32_t pct   = (s_sent > 0u) ? (s_ok * 100u) / s_sent : 0u;
    uint32_t r_x10 = (s_ok > 0u) ? (s_retries * 10u) / s_ok : 0u;
    printf("[remote] %-8s %s gear | link %s %3lu%% (retries %lu.%lu) | V %+5d T %+5d\n",
           Remote_IsArmed() ? "ARMED" : "disarmed",
           Remote_IsHighGear() ? "HIGH" : "LOW ",
           !s_radio_ok ? "NO MODULE" : (link_ok ? "OK  " : "LOST"),
           (unsigned long)pct, (unsigned long)(r_x10 / 10u), (unsigned long)(r_x10 % 10u),
           s_cmd.velocity, s_cmd.turn);
    s_sent = s_ok = s_retries = 0u;
  }
}

#endif /* TROLLEY_TASK == 5 */
