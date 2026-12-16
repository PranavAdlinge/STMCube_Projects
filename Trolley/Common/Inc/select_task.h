/**
  ******************************************************************************
  * @file    select_task.h
  * @brief   >>> CHOOSE THE TASK HERE - ONE NUMBER FOR BOTH BOARDS <<<
  *
  *  This is the only place where the task is chosen. Both projects
  *  (Trolley_Transmitter and Trolley_Receiver) read this same file, so the
  *  two boards always run matching programs.
  *
  *  How to change the task:
  *    1. Change the number on the TROLLEY_TASK line below and save.
  *    2. Build and flash the Remote      (project Trolley_Transmitter).
  *    3. Build and flash the Trolley board (project Trolley_Receiver).
  *
  *  What each board does in each task:
  *
  *    Task | Remote (Trolley_Transmitter)   | Trolley board (Trolley_Receiver)
  *    -----+--------------------------------+---------------------------------
  *     0   | board check: LED, buttons,     | board check: LED, KEY button,
  *         | serial terminal                | serial terminal (motors off)
  *     1   | joystick values + calibration  | not used (motors off)
  *     2   | radio test: sends test packets | radio test: receives and counts
  *     3   | not used                       | motor driver test from the terminal
  *     4   | joystick commands sent by radio| commands received and checked
  *         |                                | (motors off)
  *     5   | complete remote control        | complete trolley: drives the motors
  *
  *  In Task 1 and Task 3 the "not used" board only blinks its LED slowly and
  *  prints which board to look at. You can leave it switched off.
  ******************************************************************************
  */
#ifndef SELECT_TASK_H
#define SELECT_TASK_H

#ifndef TROLLEY_TASK        /* (tools/compile_check.sh sets it with -DTROLLEY_TASK=n) */
#define TROLLEY_TASK        0       /* <<< 0, 1, 2, 3, 4 or 5 */
#endif


/* ---- check (do not edit) ------------------------------------------------ */
#if (TROLLEY_TASK < 0) || (TROLLEY_TASK > 5)
#error "select_task.h: TROLLEY_TASK must be 0, 1, 2, 3, 4 or 5"
#endif

#endif /* SELECT_TASK_H */
