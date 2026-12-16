/**
  ******************************************************************************
  * @file    task3_not_used.c   (Transmitter, TROLLEY_TASK 3)
  * @brief   Task 3 tests the motors on the TROLLEY BOARD. The Remote is not
  *          used, so this program only shows that clearly:
  *            - LED: short flash every 2 seconds
  *            - terminal: a reminder every 5 seconds
  *          You can leave the Remote switched off during Task 3.
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 3)

#include "trolley_task.h"
#include "main.h"
#include "board_led.h"
#include "console.h"

static uint32_t s_last_note;

static void print_note(void)
{
  printf("Task 3 runs on the TROLLEY BOARD (motor test). The Remote is not used.\n");
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("TRANSMITTER", 3, "not used (motor test runs on the trolley board)");
  print_note();
  s_last_note = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();

  if ((now % 2000u) < 100u) Board_LED_On(); else Board_LED_Off();

  if ((now - s_last_note) >= 5000u)
  {
    s_last_note = now;
    print_note();
  }
}

#endif /* TROLLEY_TASK == 3 */
