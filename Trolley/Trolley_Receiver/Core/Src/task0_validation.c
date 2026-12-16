/**
  ******************************************************************************
  * @file    task0_validation.c   (Receiver, TROLLEY_TASK 0)
  * @brief   Task 0 - STM32 validation.
  *
  *  What it checks:
  *   - the firmware runs and the clock is 84 MHz (start-up banner)
  *   - GPIO output: on-board LED (PC13) blinks at 1 Hz
  *   - GPIO input:  on-board KEY button (PA0) is reported when pressed
  *   - serial:      a status line every second; every key you type is echoed
  *  The motors are held stopped (EL = STOP, PWM = 0) - see main.c.
  *
  *  Terminal keys:  l = LED blinking on/off   r = reset the board   h = help
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 0)

#include "trolley_task.h"
#include "app_config.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "board_key.h"
#include "console.h"

static uint32_t s_last_blink;
static uint32_t s_last_status;
static uint32_t s_loops;
static bool     s_blink = true;
static bool     s_key;

static void print_help(void)
{
  printf("Keys: l = LED blinking on/off, r = reset board, h = this help.\n");
  printf("Press the KEY button on the Black Pill to test the GPIO input.\n\n");
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("RECEIVER", 0, "STM32 validation");
  Board_Key_Init();
  printf("LED pin: %s, KEY button: %s, terminal: 115200 8N1\n",
         BOARD_PIN_NAME(LED), BOARD_PIN_NAME(KEY));
  printf("Motors held stopped: EL %s / %s = STOP, PWM 0 %%\n",
         BOARD_PIN_NAME(MOTOR1_EL), BOARD_PIN_NAME(MOTOR2_EL));
  print_help();
  s_last_blink = s_last_status = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();
  s_loops++;

  if (s_blink && ((now - s_last_blink) >= 500u))
  {
    s_last_blink = now;
    Board_LED_Toggle();
  }

  bool key = Board_Key_IsPressed();
  if (key != s_key)
  {
    s_key = key;
    printf("[GPIO] KEY %s\n", key ? "PRESSED" : "released");
  }

  int c = Console_GetChar();
  if (c >= 0)
  {
    printf("[UART] received '%c' (0x%02X)\n", (c >= 32 && c < 127) ? c : '.', c);
    switch (c)
    {
      case 'l':
        s_blink = !s_blink;
        if (!s_blink) Board_LED_Off();
        printf("LED blinking %s\n", s_blink ? "ON" : "OFF");
        break;
      case 'r':
        printf("Resetting...\n");
        HAL_Delay(20);
        NVIC_SystemReset();
        break;
      case 'h':
      case '?':
        print_help();
        break;
      default:
        break;
    }
  }

  if ((now - s_last_status) >= 1000u)
  {
    s_last_status = now;
    printf("uptime %lu s | main loop %lu /s | KEY %s\n",
           (unsigned long)(now / 1000u), (unsigned long)s_loops,
           s_key ? "PRESSED" : "released");
    s_loops = 0u;
  }
}

#endif /* TROLLEY_TASK == 0 */
