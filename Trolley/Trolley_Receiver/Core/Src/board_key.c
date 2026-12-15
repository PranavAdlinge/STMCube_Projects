/**
  ******************************************************************************
  * @file    board_key.c
  * @brief   On-board KEY button, debounced. Pin and polarity: board_config.h.
  ******************************************************************************
  */
#include "board_key.h"
#include "main.h"
#include "board_config.h"

#define DEBOUNCE_MS  20u

static bool     s_stable;
static bool     s_last_raw;
static bool     s_reported;
static uint32_t s_changed_at;

static bool read_raw(void)
{
  GPIO_PinState s = HAL_GPIO_ReadPin(KEY_GPIO_PORT, KEY_GPIO_PIN);
#if KEY_ACTIVE_LOW
  return s == GPIO_PIN_RESET;
#else
  return s == GPIO_PIN_SET;
#endif
}

void Board_Key_Init(void)
{
  GPIO_InitTypeDef init = {0};
  KEY_GPIO_CLK_ENABLE();
  init.Pin   = KEY_GPIO_PIN;
  init.Mode  = GPIO_MODE_INPUT;
#if KEY_ACTIVE_LOW
  init.Pull  = GPIO_PULLUP;
#else
  init.Pull  = GPIO_PULLDOWN;
#endif
  init.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(KEY_GPIO_PORT, &init);

  s_stable = s_last_raw = s_reported = false;
  s_changed_at = HAL_GetTick();
}

bool Board_Key_IsPressed(void)
{
  uint32_t now = HAL_GetTick();
  bool raw = read_raw();
  if (raw != s_last_raw)
  {
    s_last_raw   = raw;
    s_changed_at = now;
  }
  else if ((now - s_changed_at) >= DEBOUNCE_MS)
  {
    s_stable = raw;
  }
  return s_stable;
}

bool Board_Key_WasPressed(void)
{
  bool pressed = Board_Key_IsPressed();
  if (pressed && !s_reported)
  {
    s_reported = true;
    return true;
  }
  if (!pressed)
  {
    s_reported = false;
  }
  return false;
}
