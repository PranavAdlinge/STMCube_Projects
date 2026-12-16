/**
  ******************************************************************************
  * @file    trolley_task.h
  * @brief   Entry points of the Task 0 program (task0_validation.c).
  *          main.c calls Task_Init() once after the CubeMX peripheral init,
  *          then Task_Loop() forever.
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
