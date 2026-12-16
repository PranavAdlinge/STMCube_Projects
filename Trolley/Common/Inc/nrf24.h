/**
  ******************************************************************************
  * @file    nrf24.h
  * @brief   nRF24L01(+) driver, shared by the transmitter and the receiver.
  *
  *  SPI: the modules are wired to PB5..PB9 (see board_config.h). Those pins
  *  are not a hardware-SPI pin set on the STM32F401 (SCK on PB7 is not
  *  possible), so the driver drives SPI itself on plain GPIO pins
  *  ("software SPI", mode 0, MSB first, about 1-2 MHz). This works with any
  *  five pins, so moving a wire only means editing board_config.h.
  *
  *  Radio settings (channel, data rate, power, address, retries) come from
  *  radio_config.h, so both boards always match.
  *  The IRQ pin of the module is not used (the driver polls STATUS).
  ******************************************************************************
  */
#ifndef NRF24_H
#define NRF24_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* Registers */
#define NRF24_REG_CONFIG      0x00u
#define NRF24_REG_EN_AA       0x01u
#define NRF24_REG_EN_RXADDR   0x02u
#define NRF24_REG_SETUP_AW    0x03u
#define NRF24_REG_SETUP_RETR  0x04u
#define NRF24_REG_RF_CH       0x05u
#define NRF24_REG_RF_SETUP    0x06u
#define NRF24_REG_STATUS      0x07u
#define NRF24_REG_OBSERVE_TX  0x08u
#define NRF24_REG_RPD         0x09u
#define NRF24_REG_RX_ADDR_P0  0x0Au
#define NRF24_REG_TX_ADDR     0x10u
#define NRF24_REG_RX_PW_P0    0x11u
#define NRF24_REG_FIFO_STATUS 0x17u
#define NRF24_REG_DYNPD       0x1Cu
#define NRF24_REG_FEATURE     0x1Du

typedef enum
{
  NRF24_TX_OK = 0,      /* receiver acknowledged the packet           */
  NRF24_TX_NO_ACK,      /* all retries used, no acknowledge (MAX_RT)  */
  NRF24_TX_TIMEOUT      /* module did not respond (wiring / power?)   */
} NRF24_TxResult;

/* Sets up the pins, checks that the module answers and writes all settings
   from radio_config.h. Leaves the radio powered up in standby.
   Returns false if the module does not answer on SPI. */
bool NRF24_Init(void);

/* true if the module answers on SPI (writes and reads back an address). */
bool NRF24_IsConnected(void);

void NRF24_StartTxMode(void);   /* transmitter: PRIM_RX = 0, CE low  */
void NRF24_StartRxMode(void);   /* receiver:    PRIM_RX = 1, CE high */

/* Sends one RADIO_PAYLOAD_SIZE packet and waits (max ~20 ms) for the
   acknowledge. *retries (may be NULL) = retransmissions that were needed. */
NRF24_TxResult NRF24_Send(const uint8_t *data, uint8_t *retries);

/* Receiver: true if a packet is waiting. */
bool NRF24_Available(void);

/* Receiver: copies the oldest waiting packet (RADIO_PAYLOAD_SIZE bytes). */
void NRF24_Read(uint8_t *data);

/* Receiver: true if the signal on the channel is stronger than -64 dBm
   (RPD register). Useful as a rough "signal is strong" indicator. */
bool NRF24_StrongSignal(void);

uint8_t NRF24_ReadReg(uint8_t reg);
void    NRF24_WriteReg(uint8_t reg, uint8_t value);
uint8_t NRF24_GetStatus(void);

/* Prints all important registers and what they mean (terminal key d). */
void NRF24_PrintDetails(void);

/* Microsecond busy-wait using the CPU cycle counter (set up by NRF24_Init). */
void NRF24_DelayUs(uint32_t us);

#ifdef __cplusplus
}
#endif

#endif /* NRF24_H */
