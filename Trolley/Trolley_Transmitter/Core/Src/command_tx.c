/**
  ******************************************************************************
  * @file    command_tx.c
  * @brief   Reads the joysticks and sends drive commands by radio.
  *          See command_tx.h.
  ******************************************************************************
  */
#include "command_tx.h"
#include "main.h"
#include "app_config.h"
#include "radio_config.h"
#include "nrf24.h"
#include <stdio.h>

#define RADIO_RETRY_MS  2000u

static bool           s_radio_ok;
static uint32_t       s_last_send;
static uint32_t       s_last_ack;
static uint32_t       s_last_radio_retry;
static CommandTxStats s_stats;

static bool start_radio(void)
{
  if (!NRF24_Init())
  {
    return false;
  }
  NRF24_StartTxMode();
  return true;
}

bool CommandTx_Init(void)
{
  Joystick_Init();
  Remote_Init();
  s_radio_ok = start_radio();

  uint32_t now = HAL_GetTick();
  s_last_send = s_last_ack = s_last_radio_retry = now;
  return s_radio_ok;
}

/* Sends one command and keeps the link counters up to date. */
static void send(const TrolleyDrive *cmd, uint32_t now)
{
  uint8_t packet[TROLLEY_PKT_SIZE];
  Trolley_EncodeDrive(cmd, packet);

  uint8_t retries = 0u;
  NRF24_TxResult result = NRF24_Send(packet, &retries);
  s_stats.sent++;

  if (result == NRF24_TX_OK)
  {
    s_stats.acked++;
    s_stats.retries += retries;
    s_last_ack = now;
  }
  else if (result == NRF24_TX_TIMEOUT)
  {
    printf("[nRF24] module not answering - retrying every 2 s\n");
    s_radio_ok = false;
    s_last_radio_retry = now;
  }
  /* NRF24_TX_NO_ACK: the trolley did not answer; s_last_ack stays old */
}

bool CommandTx_Update(CommandTxCycle *out)
{
  uint32_t now = HAL_GetTick();

  /* Radio missing (loose wire, module re-plugged): try again every 2 s. */
  if (!s_radio_ok && ((now - s_last_radio_retry) >= RADIO_RETRY_MS))
  {
    s_last_radio_retry = now;
    s_radio_ok = start_radio();
    if (s_radio_ok) printf("[nRF24] module found again.\n");
  }

  if ((now - s_last_send) < RADIO_SEND_PERIOD_MS)
  {
    return false;
  }
  s_last_send = now;

  /* 1 + 2: sticks and buttons */
  Joystick_Read(&out->sticks);
  out->event = Remote_HandleButtons(&out->sticks);

  /* Safety: the trolley has not answered for a while -> disarm. */
#if (DISARM_ON_LINK_LOSS_MS > 0)
  if (Remote_IsArmed() && ((now - s_last_ack) > DISARM_ON_LINK_LOSS_MS))
  {
    Remote_Disarm();
    out->event = REMOTE_EVENT_DISARMED_NO_LINK;
  }
#endif

  /* 3 + 4: command, then send it */
  Remote_MakeCommand(&out->sticks, &out->cmd);
  if (s_radio_ok)
  {
    send(&out->cmd, now);
  }
  return true;
}

bool CommandTx_RadioOk(void)
{
  return s_radio_ok;
}

bool CommandTx_LinkOk(void)
{
  return s_radio_ok && ((HAL_GetTick() - s_last_ack) < RADIO_LINK_TIMEOUT_MS);
}

void CommandTx_TakeStats(CommandTxStats *out)
{
  *out = s_stats;
  s_stats.sent = s_stats.acked = s_stats.retries = 0u;
}
