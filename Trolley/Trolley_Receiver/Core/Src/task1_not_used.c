/**
  ******************************************************************************
  * @file    task1_not_used.c   (Receiver, TROLLEY_TASK 1)
  * @brief   Task 1 tests the joysticks on the REMOTE. The Trolley board is not
  *          used, so this program only shows that clearly:
  *            - motors stay off (main.c calls Motor_Init() in every task)
  *            - LED: short flash every 2 seconds
  *            - terminal: a reminder every 5 seconds
  *          You can leave the Trolley board switched off during Task 1.
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 1)

#include "trolley_task.h"
#include "main.h"
#include "board_led.h"
#include "console.h"

static uint32_t s_last_note;

static void print_note(void)
{
  printf("Task 1 runs on the REMOTE (joystick test). The Trolley board is not used; motors are off.\n");
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("RECEIVER", 1, "not used (joystick test runs on the remote)");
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

#endif /* TROLLEY_TASK == 1 */
