/**
  ******************************************************************************
  * @file    board_pin_macros.h
  * @brief   Helper macros that turn the "<NAME>_PORT_LETTER + <NAME>_PIN_NUMBER"
  *          settings of board_config.h into HAL names.
  *
  *          Nothing to edit here. Pins are changed in each project's
  *          Core/Inc/board_config.h.
  *
  *          Example: with  #define NRF_CE_PORT_LETTER B
  *                         #define NRF_CE_PIN_NUMBER  9
  *            BOARD_GPIO_PORT(NRF_CE)        -> GPIOB
  *            BOARD_GPIO_PIN(NRF_CE)         -> GPIO_PIN_9
  *            BOARD_GPIO_CLK_ENABLE(NRF_CE)  -> __HAL_RCC_GPIOB_CLK_ENABLE()
  *            BOARD_EXTI_IRQN(NRF_CE)        -> EXTI9_5_IRQn
  *            BOARD_EXTI_HANDLER(NRF_CE)     -> EXTI9_5_IRQHandler
  *            BOARD_PIN_NAME(NRF_CE)         -> "PB9"
  ******************************************************************************
  */
#ifndef BOARD_PIN_MACROS_H
#define BOARD_PIN_MACROS_H

#define BOARD_CAT_(a, b)              a##b
#define BOARD_CAT(a, b)               BOARD_CAT_(a, b)

#define BOARD_GPIO_PORT(name)         BOARD_CAT(GPIO, BOARD_CAT(name, _PORT_LETTER))
#define BOARD_GPIO_PIN(name)          BOARD_CAT(GPIO_PIN_, BOARD_CAT(name, _PIN_NUMBER))
#define BOARD_GPIO_CLK_ENABLE(name)   BOARD_CAT(BOARD_CAT(__HAL_RCC_GPIO, BOARD_CAT(name, _PORT_LETTER)), _CLK_ENABLE)()

/* Pin name as text, for printing: BOARD_PIN_NAME(NRF_CE) -> "PB9" */
#define BOARD_STR_(x)                 #x
#define BOARD_STR(x)                  BOARD_STR_(x)
#define BOARD_PIN_NAME(name)          "P" BOARD_STR(BOARD_CAT(name, _PORT_LETTER)) BOARD_STR(BOARD_CAT(name, _PIN_NUMBER))

/* External-interrupt line of a pin. Pins with the same NUMBER on different
   ports (PA0 / PB0) share one EXTI line, so only one of them can use it. */
#define BOARD_EXTI_IRQN_0             EXTI0_IRQn
#define BOARD_EXTI_IRQN_1             EXTI1_IRQn
#define BOARD_EXTI_IRQN_2             EXTI2_IRQn
#define BOARD_EXTI_IRQN_3             EXTI3_IRQn
#define BOARD_EXTI_IRQN_4             EXTI4_IRQn
#define BOARD_EXTI_IRQN_5             EXTI9_5_IRQn
#define BOARD_EXTI_IRQN_6             EXTI9_5_IRQn
#define BOARD_EXTI_IRQN_7             EXTI9_5_IRQn
#define BOARD_EXTI_IRQN_8             EXTI9_5_IRQn
#define BOARD_EXTI_IRQN_9             EXTI9_5_IRQn
#define BOARD_EXTI_IRQN_10            EXTI15_10_IRQn
#define BOARD_EXTI_IRQN_11            EXTI15_10_IRQn
#define BOARD_EXTI_IRQN_12            EXTI15_10_IRQn
#define BOARD_EXTI_IRQN_13            EXTI15_10_IRQn
#define BOARD_EXTI_IRQN_14            EXTI15_10_IRQn
#define BOARD_EXTI_IRQN_15            EXTI15_10_IRQn

#define BOARD_EXTI_HANDLER_0          EXTI0_IRQHandler
#define BOARD_EXTI_HANDLER_1          EXTI1_IRQHandler
#define BOARD_EXTI_HANDLER_2          EXTI2_IRQHandler
#define BOARD_EXTI_HANDLER_3          EXTI3_IRQHandler
#define BOARD_EXTI_HANDLER_4          EXTI4_IRQHandler
#define BOARD_EXTI_HANDLER_5          EXTI9_5_IRQHandler
#define BOARD_EXTI_HANDLER_6          EXTI9_5_IRQHandler
#define BOARD_EXTI_HANDLER_7          EXTI9_5_IRQHandler
#define BOARD_EXTI_HANDLER_8          EXTI9_5_IRQHandler
#define BOARD_EXTI_HANDLER_9          EXTI9_5_IRQHandler
#define BOARD_EXTI_HANDLER_10         EXTI15_10_IRQHandler
#define BOARD_EXTI_HANDLER_11         EXTI15_10_IRQHandler
#define BOARD_EXTI_HANDLER_12         EXTI15_10_IRQHandler
#define BOARD_EXTI_HANDLER_13         EXTI15_10_IRQHandler
#define BOARD_EXTI_HANDLER_14         EXTI15_10_IRQHandler
#define BOARD_EXTI_HANDLER_15         EXTI15_10_IRQHandler

#define BOARD_EXTI_IRQN(name)         BOARD_CAT(BOARD_EXTI_IRQN_, BOARD_CAT(name, _PIN_NUMBER))
#define BOARD_EXTI_HANDLER(name)      BOARD_CAT(BOARD_EXTI_HANDLER_, BOARD_CAT(name, _PIN_NUMBER))

/* Interrupt "group" of a pin number, usable in #if: 0..4 own handler,
   5..9 share one, 10..15 share one. */
#define BOARD_EXTI_GROUP(n)           (((n) <= 4) ? (n) : (((n) <= 9) ? 5 : 10))

#endif /* BOARD_PIN_MACROS_H */
