/**
  ******************************************************************************
  * @file    task2_nrf_link.c   (Receiver, TROLLEY_TASK 2)
  * @brief   Task 2 - nRF24L01 communication test, receiver side.
  *          The transmitter board must run its Task 2 at the same time.
  *
  *  1. Checks the module answers on SPI and prints its registers
  *     (must match the transmitter: channel, data rate, address).
  *  2. Listens for the transmitter's numbered PING packets and checks each
  *     one (magic byte, CRC, test pattern).
  *  3. Every second prints: packets received, packets lost (gaps in the
  *     sequence numbers), corrupted packets, and how many arrived with a
  *     strong signal (> -64 dBm).
  *
  *  Expected: "rx 20/s lost 0 bad 0". Lost packets are normal at the edge of
  *  the range; "bad" should stay 0 (if not: different settings or noise).
  *  LED: toggles on every good packet, off when nothing arrives.
  *  Keys: d = nRF24 registers, z = zero the totals, h = help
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
static bool     s_have_seq;
static uint16_t s_expected_seq;
static uint32_t s_last_rx;
static uint32_t s_last_report;
static uint32_t s_last_retry;
static uint32_t s_rx, s_lost, s_bad, s_strong;
static uint32_t s_total_rx, s_total_lost, s_total_bad;
static TrolleyPing s_last_ping;

static void print_help(void)
{
  printf("Keys: d = nRF24 registers, z = zero totals, h = help\n\n");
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
  NRF24_StartRxMode();
  printf("[nRF24] module found and configured, listening.\n");
  NRF24_PrintDetails();
  return true;
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("RECEIVER", 2, "nRF24L01 link test");
  print_help();
  s_radio_ok = radio_start();
  s_last_rx = s_last_report = s_last_retry = HAL_GetTick();
}

static void handle_packet(const uint8_t *buf, uint32_t now)
{
  TrolleyPacketType type;
  TrolleyPing ping;
  TrolleyDecodeResult r = Trolley_Decode(buf, &type, &ping, NULL);

  if (r != TROLLEY_DECODE_OK)
  {
    s_bad++;
    s_total_bad++;
    printf("[RX] bad packet: %s (bytes %02X %02X %02X %02X ...)\n",
           Trolley_DecodeResultName(r), buf[0], buf[1], buf[2], buf[3]);
    return;
  }
  if (type != TROLLEY_PKT_PING)
  {
    printf("[RX] got a DRIVE packet - the transmitter runs Task 4/5, not Task 2.\n");
    return;
  }

  if (s_have_seq)
  {
    uint16_t gap = (uint16_t)(ping.seq - s_expected_seq);
    if ((gap > 0u) && (gap < 1000u))
    {
      s_lost += gap;
      s_total_lost += gap;
    }
    else if (gap >= 1000u)
    {
      printf("[RX] sequence jumped %u -> %u (transmitter restarted?)\n", s_expected_seq, ping.seq);
    }
  }
  else
  {
    printf("[RX] first packet: seq %u, transmitter uptime %lu ms\n",
           ping.seq, (unsigned long)ping.uptime_ms);
  }
  s_have_seq     = true;
  s_expected_seq = (uint16_t)(ping.seq + 1u);
  s_last_ping    = ping;
  s_rx++;
  s_total_rx++;
  s_last_rx = now;
  Board_LED_Toggle();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  if (!s_radio_ok)
  {
    if (((now / 100u) % 2u) == 0u) Board_LED_On(); else Board_LED_Off();
    if ((now - s_last_retry) >= 2000u)
    {
      s_last_retry = now;
      printf("Retrying the nRF24 module...\n");
      s_radio_ok = radio_start();
    }
    return;
  }

  int c = Console_GetChar();
  if (c == 'd') NRF24_PrintDetails();
  if (c == 'z') { s_total_rx = s_total_lost = s_total_bad = 0u; printf("totals cleared\n"); }
  if ((c == 'h') || (c == '?')) print_help();

  while (NRF24_Available())
  {
    uint8_t buf[TROLLEY_PKT_SIZE];
    bool strong = NRF24_StrongSignal();
    NRF24_Read(buf);
    if (strong) s_strong++;
    handle_packet(buf, now);
  }

  if ((now - s_last_rx) > 500u)
  {
    Board_LED_Off();
  }

  if ((now - s_last_report) >= 1000u)
  {
    s_last_report = now;
    if (s_rx == 0u)
    {
      printf("[RX] no packets in the last second - is the transmitter on and running Task 2?\n");
    }
    else
    {
      uint32_t total = s_total_rx + s_total_lost;
      uint32_t pct   = (total > 0u) ? (s_total_rx * 100u) / total : 0u;
      printf("[RX] rx %2lu/s lost %lu bad %lu strong %2lu | last seq %5u tx-uptime %lu s | total rx %lu lost %lu bad %lu (%lu%% delivered)\n",
             (unsigned long)s_rx, (unsigned long)s_lost, (unsigned long)s_bad, (unsigned long)s_strong,
             s_last_ping.seq, (unsigned long)(s_last_ping.uptime_ms / 1000u),
             (unsigned long)s_total_rx, (unsigned long)s_total_lost, (unsigned long)s_total_bad,
             (unsigned long)pct);
    }
    s_rx = s_lost = s_bad = s_strong = 0u;
  }
}

#endif /* TROLLEY_TASK == 2 */
