/**
  ******************************************************************************
  * @file    board_led.h
  * @brief   LED helper functions. The pin and wiring come from board_config.h,
  *          so this file never needs to change when the LED moves.
  *          Shared by Trolley_Transmitter and Trolley_Receiver (Trolley/Common).
  ******************************************************************************
  */
#ifndef BOARD_LED_H
#define BOARD_LED_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "board_config.h"

void Board_LED_Init(void);    /* enable the port clock and make the pin an output (LED off) */
void Board_LED_On(void);
void Board_LED_Off(void);
void Board_LED_Toggle(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_LED_H */
