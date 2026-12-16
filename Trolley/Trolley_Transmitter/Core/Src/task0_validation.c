/**
  ******************************************************************************
  * @file    task0_validation.c   (Transmitter, TROLLEY_TASK 0)
  * @brief   Task 0 - STM32 validation.
  *
  *  What it checks:
  *   - the firmware runs and the clock is 84 MHz (start-up banner)
  *   - GPIO output: on-board LED (PC13) blinks at 1 Hz
  *   - GPIO input:  both joystick buttons (PA2, PA5) are reported when pressed
  *   - serial:      a status line every second; every key you type is echoed
  *
  *  Terminal keys:  l = LED blinking on/off   r = reset the board   h = help
  *
  *  Expected: banner, then "uptime 1 s ...", "uptime 2 s ...", LED blinking,
  *  "[GPIO] J1 button PRESSED" when the joystick 1 stick is pushed down.
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 0)

#include "trolley_task.h"
#include "app_config.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "console.h"
#include "joystick.h"

static uint32_t s_last_blink;
static uint32_t s_last_status;
static uint32_t s_loops;
static bool     s_blink = true;
static bool     s_btn1;
static bool     s_btn2;

static void print_help(void)
{
  printf("Keys: l = LED blinking on/off, r = reset board, h = this help.\n");
  printf("Press the joystick buttons to test the GPIO inputs.\n\n");
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("TRANSMITTER", 0, "STM32 validation");
  Joystick_Init();   /* sets up the joystick button pins (board_config.h) */
  printf("LED pin: %s, joystick buttons: %s / %s, terminal: 115200 8N1\n",
         BOARD_PIN_NAME(LED), BOARD_PIN_NAME(JOY1_BTN), BOARD_PIN_NAME(JOY2_BTN));
  print_help();
  s_last_blink = s_last_status = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();
  s_loops++;

  /* GPIO output: 1 Hz blink */
  if (s_blink && ((now - s_last_blink) >= 500u))
  {
    s_last_blink = now;
    Board_LED_Toggle();
  }

  /* GPIO input: report button changes */
  JoystickState js;
  Joystick_Read(&js);
  if (js.btn1 != s_btn1)
  {
    s_btn1 = js.btn1;
    printf("[GPIO] J1 button %s\n", s_btn1 ? "PRESSED" : "released");
  }
  if (js.btn2 != s_btn2)
  {
    s_btn2 = js.btn2;
    printf("[GPIO] J2 button %s\n", s_btn2 ? "PRESSED" : "released");
  }

  /* Serial input: echo + commands */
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

  /* Serial output: status every second */
  if ((now - s_last_status) >= 1000u)
  {
    s_last_status = now;
    printf("uptime %lu s | main loop %lu /s | J1 btn %s | J2 btn %s\n",
           (unsigned long)(now / 1000u), (unsigned long)s_loops,
           s_btn1 ? "PRESSED " : "released", s_btn2 ? "PRESSED " : "released");
    s_loops = 0u;
  }
}

#endif /* TROLLEY_TASK == 0 */
