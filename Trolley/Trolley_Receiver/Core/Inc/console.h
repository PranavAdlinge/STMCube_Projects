/**
  ******************************************************************************
  * @file    console.h
  * @brief   Serial terminal (UART) for both boards: printf() output and
  *          single-key commands.
  *
  *          The UART is chosen in each board's board_config.h
  *          (CONSOLE_UART_HANDLE) and set up in the project's .ioc:
  *            Transmitter: USART1, TX = PA9, RX = PA10
  *            Receiver:    USART2, TX = PA2, RX = PA3
  *          Terminal settings: 115200 baud, 8 data bits, no parity, 1 stop bit.
  *          Connect a USB-UART adapter: adapter RX <- board TX,
  *          adapter TX -> board RX, GND <-> GND (3.3 V logic).
  ******************************************************************************
  */
#ifndef CONSOLE_H
#define CONSOLE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdint.h>

/* Call once after the UART is initialised (MX_USARTx_UART_Init). */
void Console_Init(void);

/* Returns the next received character, or -1 if none is waiting. Never blocks. */
int  Console_GetChar(void);

/* Prints the start-up banner: board, role, task, clock, chip ID, reset cause. */
void Console_PrintBanner(const char *role, int task_number, const char *task_name);

#ifdef __cplusplus
}
#endif

#endif /* CONSOLE_H */
