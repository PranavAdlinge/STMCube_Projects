/**
  ******************************************************************************
  * @file    board_key.h
  * @brief   On-board KEY button (pin in board_config.h, default PA0).
  ******************************************************************************
  */
#ifndef BOARD_KEY_H
#define BOARD_KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

void Board_Key_Init(void);
bool Board_Key_IsPressed(void);    /* debounced level           */
bool Board_Key_WasPressed(void);   /* true once for every press */

#ifdef __cplusplus
}
#endif

#endif /* BOARD_KEY_H */
