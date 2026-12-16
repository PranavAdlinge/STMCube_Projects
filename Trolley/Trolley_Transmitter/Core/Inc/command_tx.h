/**
  ******************************************************************************
  * @file    command_tx.h
  * @brief   The remote's main job, used by Task 4 and Task 5:
  *          every RADIO_SEND_PERIOD_MS (20 ms = 50 times per second)
  *            1. read the joysticks and buttons          (joystick.c)
  *            2. handle ARM / DISARM and the gear        (remote.c)
  *            3. turn the sticks into wheel speeds       (remote.c)
  *            4. send that command by radio, count ACKs  (nRF24)
  *          It also disarms the remote when the trolley stops answering
  *          (DISARM_ON_LINK_LOSS_MS) and restarts the radio module if it
  *          stops responding.
  *
  *          The receiver has the matching module command_rx.c.
  ******************************************************************************
  */
#ifndef COMMAND_TX_H
#define COMMAND_TX_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "joystick.h"
#include "remote.h"
#include "trolley_protocol.h"

/* What happened in one send cycle. */
typedef struct
{
  JoystickState sticks;     /* joystick reading used for this command        */
  TrolleyDrive  cmd;        /* the command that was sent                     */
  RemoteEvent   event;      /* button / link event, REMOTE_EVENT_NONE if none */
} CommandTxCycle;

/* Link quality since the last CommandTx_TakeStats() call. */
typedef struct
{
  uint32_t sent;            /* commands sent                                 */
  uint32_t acked;           /* commands the trolley confirmed                */
  uint32_t retries;         /* extra transmissions needed for the confirmed ones */
} CommandTxStats;

/* Sets up the joysticks, the remote logic and the radio (transmit mode).
   Returns false if the radio module was not found (it is retried every 2 s). */
bool CommandTx_Init(void);

/* Call from the main loop as often as possible. Returns true when a new
   command was made and sent; *out then describes it. */
bool CommandTx_Update(CommandTxCycle *out);

bool CommandTx_RadioOk(void);   /* radio module found and answering        */
bool CommandTx_LinkOk(void);    /* trolley confirmed a command recently     */

/* Copies the counters and sets them back to 0. */
void CommandTx_TakeStats(CommandTxStats *out);

#ifdef __cplusplus
}
#endif

#endif /* COMMAND_TX_H */
