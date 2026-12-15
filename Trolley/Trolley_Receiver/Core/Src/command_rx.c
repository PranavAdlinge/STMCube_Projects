/**
  ******************************************************************************
  * @file    command_rx.c
  * @brief   DRIVE command reception and validation. See command_rx.h.
  ******************************************************************************
  */
#include "command_rx.h"
#include "main.h"
#include "nrf24.h"
#include "radio_config.h"
#include <stdio.h>

#define HEALTH_CHECK_MS   500u
#define RETRY_MS          2000u
#define CONFIG_RX_BITS    0x03u    /* PWR_UP | PRIM_RX */

static bool           s_radio_ok;
static bool           s_have_cmd;
static bool           s_have_seq;
static uint16_t       s_expected_seq;
static TrolleyDrive   s_last;
static uint32_t       s_last_valid_ms;
static uint32_t       s_last_check;
static uint32_t       s_restarts;
static CommandRxStats s_stats;

static bool start_radio(void)
{
  if (!NRF24_Init())
  {
    return false;
  }
  NRF24_StartRxMode();
  return true;
}

bool CommandRx_Init(void)
{
  s_radio_ok   = start_radio();
  s_last_check = HAL_GetTick();
  return s_radio_ok;
}

static void handle(const uint8_t *buf, bool strong, uint32_t now, bool *got)
{
  TrolleyPacketType type;
  TrolleyDrive d;
  TrolleyDecodeResult r = Trolley_Decode(buf, &type, NULL, &d);

  if (r != TROLLEY_DECODE_OK)
  {
    s_stats.bad++;
    return;
  }
  if (type != TROLLEY_PKT_DRIVE)
  {
    s_stats.wrong_type++;
    return;
  }

  if (s_have_seq)
  {
    uint16_t gap = (uint16_t)(d.seq - s_expected_seq);
    if ((gap > 0u) && (gap < 1000u))
    {
      s_stats.lost += gap;
    }
  }
  s_have_seq     = true;
  s_expected_seq = (uint16_t)(d.seq + 1u);

  s_last          = d;
  s_have_cmd      = true;
  s_last_valid_ms = now;
  s_stats.received++;
  if (strong) s_stats.strong++;
  *got = true;
}

bool CommandRx_Poll(void)
{
  uint32_t now = HAL_GetTick();
  bool got = false;

  if (!s_radio_ok)
  {
    if ((now - s_last_check) >= RETRY_MS)
    {
      s_last_check = now;
      s_radio_ok = start_radio();
      if (s_radio_ok) printf("[nRF24] module found again, listening.\n");
    }
    return false;
  }

  /* The module loses its settings if its supply dips (motor start-up):
     then it is no longer powered-up in RX mode. Check and restart. */
  if ((now - s_last_check) >= HEALTH_CHECK_MS)
  {
    s_last_check = now;
    uint8_t cfg = NRF24_ReadReg(NRF24_REG_CONFIG);
    if ((cfg & CONFIG_RX_BITS) != CONFIG_RX_BITS)
    {
      s_restarts++;
      printf("[nRF24] module was reset (CONFIG=0x%02X) - restarting radio (%lu)\n",
             cfg, (unsigned long)s_restarts);
      s_radio_ok = start_radio();
      return false;
    }
  }

  uint8_t guard = 0u;
  while (NRF24_Available() && (guard++ < 8u))
  {
    uint8_t buf[TROLLEY_PKT_SIZE];
    bool strong = NRF24_StrongSignal();
    NRF24_Read(buf);
    handle(buf, strong, now, &got);
  }
  return got;
}

const TrolleyDrive *CommandRx_Last(void)
{
  return &s_last;
}

uint32_t CommandRx_MsSinceLast(void)
{
  return s_have_cmd ? (HAL_GetTick() - s_last_valid_ms) : UINT32_MAX;
}

bool CommandRx_LinkOk(void)
{
  return s_have_cmd && ((HAL_GetTick() - s_last_valid_ms) < RADIO_LINK_TIMEOUT_MS);
}

bool CommandRx_RadioOk(void)
{
  return s_radio_ok;
}

uint32_t CommandRx_RadioRestarts(void)
{
  return s_restarts;
}

void CommandRx_TakeStats(CommandRxStats *out)
{
  *out = s_stats;
  s_stats.received = s_stats.lost = s_stats.bad = s_stats.wrong_type = s_stats.strong = 0u;
}
