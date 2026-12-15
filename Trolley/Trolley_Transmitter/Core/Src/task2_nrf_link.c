/**
  ******************************************************************************
  * @file    task2_nrf_link.c   (Transmitter, TROLLEY_TASK 2)
  * @brief   Task 2 - nRF24L01 communication test, transmitter side.
  *          The receiver board must run its Task 2 at the same time.
  *
  *  1. Checks the module answers on SPI and prints its registers
  *     (channel, data rate, power, address - compare with the receiver).
  *  2. Sends a numbered PING packet every TASK2_PING_PERIOD_MS (20 per s).
  *     Each packet carries a counter, the uptime and a test pattern + CRC.
  *  3. Every second prints: packets sent, acknowledged by the receiver,
  *     not acknowledged, success %, and the average number of retries.
  *
  *  Expected with the receiver running: "ok 20/20 (100%)", retries ~0.
  *  Receiver off: "no-ack 20" - the transmitter alone cannot get ACKs.
  *  LED: toggles on every acknowledged packet (fast flicker = good link),
  *       off = no link, fast blink = module not found.
  *
  *  Keys:  d = print nRF24 registers   p = pause / resume sending   h = help
  ******************************************************************************
  */
#include "app_config.h"
#if (TROLLEY_TASK == 2)

#include "trolley_task.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "console.h"
#include "nrf24.h"
#include "radio_config.h"
#include "trolley_protocol.h"

static bool     s_radio_ok;
static bool     s_paused;
static uint16_t s_seq;
static uint32_t s_last_send;
static uint32_t s_last_report;
static uint32_t s_sent, s_ok, s_noack, s_timeout, s_retries;
static uint32_t s_total_sent, s_total_ok;

static void print_help(void)
{
  printf("Keys: d = nRF24 registers, p = pause/resume, h = help\n\n");
}

static bool radio_start(void)
{
  printf("nRF24 pins: CE=%s CSN=%s SCK=%s MOSI=%s MISO=%s (software SPI)\n",
         BOARD_PIN_NAME(NRF_CE), BOARD_PIN_NAME(NRF_CSN), BOARD_PIN_NAME(NRF_SCK),
         BOARD_PIN_NAME(NRF_MOSI), BOARD_PIN_NAME(NRF_MISO));
  if (!NRF24_Init())
  {
    return false;
  }
  NRF24_StartTxMode();
  printf("[nRF24] module found and configured.\n");
  NRF24_PrintDetails();
  return true;
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("TRANSMITTER", 2, "nRF24L01 link test");
  print_help();
  s_radio_ok = radio_start();
  s_last_send = s_last_report = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  if (!s_radio_ok)
  {
    /* fast blink and retry every 2 s, so a re-plugged module is found */
    if ((now - s_last_send) >= 100u)
    {
      s_last_send = now;
      Board_LED_Toggle();
    }
    if ((now - s_last_report) >= 2000u)
    {
      s_last_report = now;
      printf("Retrying the nRF24 module...\n");
      s_radio_ok = radio_start();
    }
    return;
  }

  int c = Console_GetChar();
  if (c == 'd') NRF24_PrintDetails();
  if (c == 'p') { s_paused = !s_paused; printf(s_paused ? "paused\n" : "sending\n"); }
  if ((c == 'h') || (c == '?')) print_help();

  if (!s_paused && ((now - s_last_send) >= TASK2_PING_PERIOD_MS))
  {
    s_last_send = now;

    uint8_t buf[TROLLEY_PKT_SIZE];
    TrolleyPing ping = { .seq = s_seq++, .uptime_ms = now };
    Trolley_EncodePing(&ping, buf);

    uint8_t retries = 0u;
    NRF24_TxResult r = NRF24_Send(buf, &retries);
    s_sent++;
    s_total_sent++;
    switch (r)
    {
      case NRF24_TX_OK:
        s_ok++;
        s_total_ok++;
        s_retries += retries;
        Board_LED_Toggle();
        break;
      case NRF24_TX_NO_ACK:
        s_noack++;
        Board_LED_Off();
        break;
      default:
        s_timeout++;
        Board_LED_Off();
        break;
    }
  }

  if ((now - s_last_report) >= 1000u)
  {
    s_last_report = now;
    uint32_t pct   = (s_sent > 0u) ? (s_ok * 100u) / s_sent : 0u;
    uint32_t r_x10 = (s_ok > 0u) ? (s_retries * 10u) / s_ok : 0u;
    uint32_t total_pct = (s_total_sent > 0u) ? (s_total_ok * 100u) / s_total_sent : 0u;
    printf("[TX] seq %5u | sent %2lu ok %2lu (%3lu%%) no-ack %2lu timeout %lu | retries avg %lu.%lu | total %lu%%%s\n",
           s_seq, (unsigned long)s_sent, (unsigned long)s_ok, (unsigned long)pct,
           (unsigned long)s_noack, (unsigned long)s_timeout,
           (unsigned long)(r_x10 / 10u), (unsigned long)(r_x10 % 10u),
           (unsigned long)total_pct,
           (s_ok == 0u && s_sent > 0u) ? "  <- receiver not answering: is it on, running Task 2?" : "");
    if (s_timeout > 0u)
    {
      printf("[TX] timeouts: the module stopped answering - check its power and wires.\n");
    }
    s_sent = s_ok = s_noack = s_timeout = s_retries = 0u;
  }
}

#endif /* TROLLEY_TASK == 2 */
