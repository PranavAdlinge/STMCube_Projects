/**
  ******************************************************************************
  * @file    task3_motor_test.c   (Receiver, TROLLEY_TASK 3)
  * @brief   Task 3 - BLDC motor driver (JYQD_V7.3E2) test from the terminal.
  *          No radio needed.
  *
  *  !! Lift the wheels off the ground. Speed is limited to TASK3_MAX_PERCENT. !!
  *
  *  Tests: enable / disable (EL), speed variation (PWM on VR), direction
  *  (Z/F), and the response of the motor, measured from the driver's
  *  Signal output (pulses -> Hz -> RPM -> wheel km/h).
  *
  *  Keys
  *    1 / 2 / 3   select motor driver 1, driver 2, or both (default: both)
  *    e / d       enable (EL = RUN) / disable (EL = STOP)
  *    f / r       direction forward / reverse (ramps to 0, waits, then turns)
  *    + / -       speed up / down by TASK3_STEP_PERCENT
  *    0           speed 0 (ramped)
  *    m           speed = TASK3_MAX_PERCENT
  *    a           automatic test: ramps through several speeds both ways and
  *                prints a table of speed vs. measured RPM
  *    space / x   STOP everything at once (also the KEY button on the board)
  *    h           help
  *
  *  What to check:
  *    - 'e' then '+': motor starts, RPM rises with every '+'
  *    - 'd' while running: motor stops even though the PWM is still on
  *    - 'r': motor slows to 0, waits until the wheel has stopped, then runs
  *      the other way
  *    - with 'f' each wheel must roll the trolley FORWARD; if one does not,
  *      set MOTORx_DIR_INVERT for it in board_config.h
  *    - turn a wheel one full turn by hand (driver powered, EL = STOP): the
  *      pulse count rises by MOTOR_SIGNAL_PULSES_PER_REV
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 3)

#include "trolley_task.h"
#include "app_config.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "board_key.h"
#include "console.h"
#include "motor.h"

#define SEL_1     0x01u
#define SEL_2     0x02u
#define SEL_BOTH  (SEL_1 | SEL_2)

static uint8_t  s_sel = SEL_BOTH;
static int32_t  s_speed_pct;           /* 0..TASK3_MAX_PERCENT          */
static bool     s_forward = true;
static uint32_t s_last_print;

/* automatic test: speeds in thirds of TASK3_MAX_PERCENT (30 % -> 10, 20, 30) */
static const int8_t s_auto_steps[] = { 1, 2, 3, 0, -1, -2, -3, 0 };
#define AUTO_STEP_COUNT  ((int)(sizeof(s_auto_steps) / sizeof(s_auto_steps[0])))
static int      s_auto_index = -1;     /* -1 = not running */
static uint32_t s_auto_step_start;
static uint32_t s_auto_rpm[AUTO_STEP_COUNT][MOTOR_COUNT];
static uint32_t s_auto_hz[AUTO_STEP_COUNT][MOTOR_COUNT];
static uint32_t s_auto_kmh10[AUTO_STEP_COUNT][MOTOR_COUNT];

/* Speed of automatic test step i, in %. */
static int32_t auto_pct(int i)
{
  return ((int32_t)s_auto_steps[i] * TASK3_MAX_PERCENT) / 3;
}

static bool selected(MotorId m)
{
  return (s_sel & (1u << m)) != 0u;
}

static void print_help(void)
{
  printf("Keys: 1/2/3 select driver 1/2/both | e/d enable/disable | f/r forward/reverse\n");
  printf("      +/- speed %d%% steps | 0 zero | m max (%d%%) | a auto test | space/x STOP | h help\n",
         TASK3_STEP_PERCENT, TASK3_MAX_PERCENT);
  printf("!! Wheels off the ground. KEY button on the board = STOP. !!\n\n");
}

static int32_t clamp_pct(int32_t p)
{
  int32_t lim = TASK3_MAX_PERCENT;
  if (lim > MOTOR_MAX_SPEED_PERCENT) lim = MOTOR_MAX_SPEED_PERCENT;
  if (p >  lim) return lim;
  if (p < -lim) return -lim;
  return p;
}

/* Sends the current speed / direction to the selected motors. */
static void apply(void)
{
  int32_t v = clamp_pct(s_speed_pct) * 10;
  if (!s_forward) v = -v;
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    if (selected((MotorId)i)) Motor_SetTarget((MotorId)i, (int16_t)v);
  }
}

static void set_enabled(bool on)
{
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    if (selected((MotorId)i)) Motor_SetEnabled((MotorId)i, on);
  }
  printf(">>> %s %s\n", (s_sel == SEL_BOTH) ? "both drivers" : (s_sel == SEL_1) ? "driver 1" : "driver 2",
         on ? "ENABLED (EL = RUN)" : "DISABLED (EL = STOP)");
}

static void stop_all(const char *why)
{
  Motor_EmergencyStop();
  s_speed_pct  = 0;
  s_auto_index = -1;
  printf(">>> STOP (%s): PWM 0, EL = STOP on both drivers\n", why);
}

static void print_status(void)
{
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    MotorId m = (MotorId)i;
    uint32_t kmh10 = Motor_GetSpeedKmh10(m);
    printf("%s%s EL %-4s tgt %+5d out %+5d%s | sig %4lu Hz %4lu rpm %2lu.%lu km/h (pulses %lu)   ",
           selected(m) ? "*" : " ", Motor_Name(m),
           Motor_IsEnabled(m) ? "RUN" : "STOP",
           Motor_GetTarget(m), Motor_GetOutput(m),
           Motor_IsWaitingToReverse(m) ? " (reversing)" : "",
           (unsigned long)Motor_GetSignalHz(m), (unsigned long)Motor_GetRpm(m),
           (unsigned long)(kmh10 / 10u), (unsigned long)(kmh10 % 10u),
           (unsigned long)Motor_GetPulseCount(m));
  }
  printf("\n");
}

static void auto_start(void)
{
  printf("\n=== Automatic test: %d steps of %u ms on %s ===\n", AUTO_STEP_COUNT,
         (unsigned)TASK3_AUTO_STEP_MS,
         (s_sel == SEL_BOTH) ? "both drivers" : (s_sel == SEL_1) ? "driver 1" : "driver 2");
  set_enabled(true);
  s_auto_index = 0;
  s_auto_step_start = HAL_GetTick();
  int32_t p = clamp_pct(auto_pct(0));
  s_forward = (p >= 0);
  s_speed_pct = (p >= 0) ? p : -p;
  apply();
}

static void auto_finish(void)
{
  printf("\n=== Automatic test result (speed measured at the end of each step) ===\n");
  printf(" step  set speed |  M1 Hz  M1 rpm  M1 km/h |  M2 Hz  M2 rpm  M2 km/h\n");
  for (int s = 0; s < AUTO_STEP_COUNT; s++)
  {
    printf("  %d     %+4d %%   | %6lu  %6lu  %4lu.%lu   | %6lu  %6lu  %4lu.%lu\n", s + 1,
           (int)clamp_pct(auto_pct(s)),
           (unsigned long)s_auto_hz[s][0], (unsigned long)s_auto_rpm[s][0],
           (unsigned long)(s_auto_kmh10[s][0] / 10u), (unsigned long)(s_auto_kmh10[s][0] % 10u),
           (unsigned long)s_auto_hz[s][1], (unsigned long)s_auto_rpm[s][1],
           (unsigned long)(s_auto_kmh10[s][1] / 10u), (unsigned long)(s_auto_kmh10[s][1] % 10u));
  }
  printf("Check: RPM rises with speed, is 0 at 0 %%, similar forward and reverse,\n");
  printf("and both drivers give similar values at the same speed.\n\n");
  s_auto_index = -1;
  s_speed_pct  = 0;
  apply();
}

static void auto_run(uint32_t now)
{
  /* a step only starts counting once a direction change has finished */
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    if (selected((MotorId)i) && Motor_IsWaitingToReverse((MotorId)i))
    {
      s_auto_step_start = now;
      return;
    }
  }
  if ((now - s_auto_step_start) < TASK3_AUTO_STEP_MS)
  {
    return;
  }
  /* record the step that just finished */
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    s_auto_hz[s_auto_index][i]  = Motor_GetSignalHz((MotorId)i);
    s_auto_rpm[s_auto_index][i] = Motor_GetRpm((MotorId)i);
    s_auto_kmh10[s_auto_index][i] = Motor_GetSpeedKmh10((MotorId)i);
  }
  printf("  step %d (%+d %%) done: M1 %lu rpm, M2 %lu rpm\n", s_auto_index + 1,
         (int)clamp_pct(auto_pct(s_auto_index)),
         (unsigned long)s_auto_rpm[s_auto_index][0], (unsigned long)s_auto_rpm[s_auto_index][1]);

  s_auto_index++;
  if (s_auto_index >= AUTO_STEP_COUNT)
  {
    auto_finish();
    return;
  }
  s_auto_step_start = now;
  int32_t p = clamp_pct(auto_pct(s_auto_index));
  if (p != 0) s_forward = (p > 0);
  s_speed_pct = (p >= 0) ? p : -p;
  apply();
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("RECEIVER", 3, "BLDC motor driver test");
  Board_Key_Init();
  printf("Driver 1: EL %s  Z/F %s  Signal %s  VR %s\n",
         BOARD_PIN_NAME(MOTOR1_EL), BOARD_PIN_NAME(MOTOR1_DIR), BOARD_PIN_NAME(MOTOR1_SIG),
         MOTOR1_VR_PIN_TEXT);
  printf("Driver 2: EL %s  Z/F %s  Signal %s  VR %s\n",
         BOARD_PIN_NAME(MOTOR2_EL), BOARD_PIN_NAME(MOTOR2_DIR), BOARD_PIN_NAME(MOTOR2_SIG),
         MOTOR2_VR_PIN_TEXT);
  printf("EL run level %d, Z/F forward level %d, PWM 10 kHz, ramp +%d/-%d per mille/s, reverse pause %d ms\n",
         MOTOR_EL_RUN_LEVEL, MOTOR_DIR_FORWARD_LEVEL, MOTOR_ACCEL_PER_S, MOTOR_DECEL_PER_S,
         MOTOR_REVERSE_DELAY_MS);
  printf("Motor: %d Signal pulses per wheel turn, wheel %d mm (for rpm and km/h)\n",
         MOTOR_SIGNAL_PULSES_PER_REV, WHEEL_DIAMETER_MM);
  print_help();
  s_last_print = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();
  Motor_Update();

  if (Board_Key_WasPressed())
  {
    stop_all("KEY button");
  }

  int c = Console_GetChar();
  if (c >= 0)
  {
    if ((s_auto_index >= 0) && (c != 'h') && (c != '?'))
    {
      stop_all("key pressed during automatic test");
      c = -1;
    }
    switch (c)
    {
      case '1': s_sel = SEL_1;    printf(">>> driver 1 selected\n"); break;
      case '2': s_sel = SEL_2;    printf(">>> driver 2 selected\n"); break;
      case '3': s_sel = SEL_BOTH; printf(">>> both drivers selected\n"); break;
      case 'e': set_enabled(true);  break;
      case 'd': set_enabled(false); break;
      case 'f': s_forward = true;  apply(); printf(">>> direction FORWARD\n"); break;
      case 'r': s_forward = false; apply(); printf(">>> direction REVERSE\n"); break;
      case '+':
      case '=':
        s_speed_pct = clamp_pct(s_speed_pct + TASK3_STEP_PERCENT);
        apply();
        printf(">>> speed %ld %%\n", (long)s_speed_pct);
        break;
      case '-':
        s_speed_pct -= TASK3_STEP_PERCENT;
        if (s_speed_pct < 0) s_speed_pct = 0;
        apply();
        printf(">>> speed %ld %%\n", (long)s_speed_pct);
        break;
      case '0': s_speed_pct = 0; apply(); printf(">>> speed 0 %%\n"); break;
      case 'm':
        s_speed_pct = clamp_pct(TASK3_MAX_PERCENT);
        apply();
        printf(">>> speed %ld %% (test maximum)\n", (long)s_speed_pct);
        break;
      case 'a': auto_start(); break;
      case ' ':
      case 'x': stop_all("terminal"); break;
      case 'h':
      case '?': print_help(); break;
      default: break;
    }
  }

  if (s_auto_index >= 0)
  {
    auto_run(now);
  }

  if ((now - s_last_print) >= TASK3_PRINT_PERIOD_MS)
  {
    s_last_print = now;
    Board_LED_Toggle();
    print_status();
  }
}

#endif /* TROLLEY_TASK == 3 */
