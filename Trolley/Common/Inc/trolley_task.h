/**
  ******************************************************************************
  * @file    trolley_task.h
  * @brief   Entry points of the task program selected by TROLLEY_TASK in the
  *          project's Core/Inc/app_config.h.
  *
  *          main.c calls Task_Init() once after the CubeMX peripheral init,
  *          then Task_Loop() forever. Each Core/Src/taskN_*.c file implements
  *          these two functions only when TROLLEY_TASK == N, so exactly one
  *          task program is built into the firmware.
  ******************************************************************************
  */
#ifndef TROLLEY_TASK_H
#define TROLLEY_TASK_H

#ifdef __cplusplus
extern "C" {
#endif

void Task_Init(void);
void Task_Loop(void);

#ifdef __cplusplus
}
#endif

#endif /* TROLLEY_TASK_H */
