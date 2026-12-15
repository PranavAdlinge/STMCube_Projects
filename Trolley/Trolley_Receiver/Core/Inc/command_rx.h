/**
  ******************************************************************************
  * @file    command_rx.h
  * @brief   Receives and checks DRIVE commands from the transmitter
  *          (Task 4 and Task 5): decode + validation, lost-packet counting,
  *          link timeout, and automatic radio restart if the nRF24 module
  *          was reset (e.g. by a voltage dip when the motors start).
  ******************************************************************************
  */
#ifndef COMMAND_RX_H
#define COMMAND_RX_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "trolley_protocol.h"

typedef struct
{
  uint32_t received;        /* valid DRIVE packets            */
  uint32_t lost;            /* gaps in the sequence numbers   */
  uint32_t bad;             /* failed magic / CRC / range     */
  uint32_t wrong_type;      /* valid but not DRIVE (e.g. PING from Task 2) */
  uint32_t strong;          /* packets with signal > -64 dBm  */
} CommandRxStats;

/* Starts the radio in receive mode. Returns false if the module is missing
   (CommandRx_Poll keeps retrying every 2 s). */
bool CommandRx_Init(void);

/* Reads every waiting packet. Returns true if at least one new valid DRIVE
   command arrived (then CommandRx_Last() is the newest). */
bool CommandRx_Poll(void);

const TrolleyDrive *CommandRx_Last(void);

/* true if a valid command arrived within RADIO_LINK_TIMEOUT_MS. */
bool     CommandRx_LinkOk(void);
uint32_t CommandRx_MsSinceLast(void);   /* UINT32_MAX if nothing received yet */
bool     CommandRx_RadioOk(void);
uint32_t CommandRx_RadioRestarts(void);

/* Counters since the previous call (then reset to 0). */
void CommandRx_TakeStats(CommandRxStats *out);

#ifdef __cplusplus
}
#endif

#endif /* COMMAND_RX_H */
