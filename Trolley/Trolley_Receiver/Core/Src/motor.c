/**
  ******************************************************************************
  * @file    motor.c
  * @brief   JYQD_V7.3E2 BLDC driver control. See motor.h.
  *
  *  - EL and Z/F: plain GPIO outputs (pins in board_config.h).
  *  - VR: PWM on TIM1 (set up by CubeMX in MX_TIM1_Init, started here).
  *  - Signal: plain GPIO input with a rising-edge interrupt; the pulses are
  *    counted and turned into Hz / RPM every MOTOR_SPEED_WINDOW_MS.
  *    The interrupt handlers (EXTIx_IRQHandler) are defined at the end of
  *    this file, because these pins are not in the .ioc.
  ******************************************************************************
  */
#include "motor.h"
#include "main.h"
#include "board_config.h"
#include "app_config.h"

extern TIM_HandleTypeDef MOTOR_PWM_TIMER;

#define MOTOR_SPEED_WINDOW_MS  500u
#define SPEED_LIMIT            ((int32_t)MOTOR_MAX_SPEED_PERCENT * 10)
#define ACCEL_STEP             ((int32_t)((MOTOR_ACCEL_PER_S * MOTOR_UPDATE_PERIOD_MS) / 1000))
#define DECEL_STEP             ((int32_t)((MOTOR_DECEL_PER_S * MOTOR_UPDATE_PERIOD_MS) / 1000))

typedef struct
{
  GPIO_TypeDef *el_port;
  uint16_t      el_pin;
  GPIO_TypeDef *dir_port;
  uint16_t      dir_pin;
  GPIO_TypeDef *sig_port;
  uint16_t      sig_pin;
  uint32_t      pwm_channel;
  bool          dir_invert;
} MotorHw;

typedef struct
{
  bool     enabled;
  bool     forward;          /* direction currently on the Z/F pin        */
  int32_t  target;           /* -1000..+1000                               */
  int32_t  output;           /* -1000..+1000, what the PWM shows now      */
  uint32_t zero_since;       /* when output last became 0                 */
  uint32_t last_motion;      /* when the last Signal pulse was seen       */
  uint32_t seen_pulses;      /* pulse count at that time                  */
  uint32_t hz;
  uint32_t window_start_count;
} MotorState;

static const MotorHw s_hw[MOTOR_COUNT] =
{
  { MOTOR1_EL_GPIO_PORT, MOTOR1_EL_GPIO_PIN, MOTOR1_DIR_GPIO_PORT, MOTOR1_DIR_GPIO_PIN,
    MOTOR1_SIG_GPIO_PORT, MOTOR1_SIG_GPIO_PIN, MOTOR1_PWM_CHANNEL, (MOTOR1_DIR_INVERT != 0) },
  { MOTOR2_EL_GPIO_PORT, MOTOR2_EL_GPIO_PIN, MOTOR2_DIR_GPIO_PORT, MOTOR2_DIR_GPIO_PIN,
    MOTOR2_SIG_GPIO_PORT, MOTOR2_SIG_GPIO_PIN, MOTOR2_PWM_CHANNEL, (MOTOR2_DIR_INVERT != 0) },
};

static MotorState        s_st[MOTOR_COUNT];
static volatile uint32_t s_pulses[MOTOR_COUNT];
static uint32_t          s_last_ramp;
static uint32_t          s_last_speed;

/* ------------------------------------------------------------------------ */
static GPIO_PinState level(bool high)
{
  return high ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

static void write_el(MotorId m, bool run)
{
  bool high = run ? (MOTOR_EL_RUN_LEVEL != 0) : (MOTOR_EL_RUN_LEVEL == 0);
  HAL_GPIO_WritePin(s_hw[m].el_port, s_hw[m].el_pin, level(high));
}

static void write_dir(MotorId m, bool forward)
{
  bool fwd_on_pin = forward != s_hw[m].dir_invert;
  bool high = fwd_on_pin ? (MOTOR_DIR_FORWARD_LEVEL != 0) : (MOTOR_DIR_FORWARD_LEVEL == 0);
  HAL_GPIO_WritePin(s_hw[m].dir_port, s_hw[m].dir_pin, level(high));
}

static void write_pwm(MotorId m, int32_t output)
{
  uint32_t mag    = (uint32_t)((output < 0) ? -output : output);
  uint32_t period = __HAL_TIM_GET_AUTORELOAD(&MOTOR_PWM_TIMER) + 1u;
  uint32_t ccr    = (mag * period) / 1000u;
  if (ccr > period) ccr = period;
#if MOTOR_PWM_INVERT
  ccr = period - ccr;
#endif
  __HAL_TIM_SET_COMPARE(&MOTOR_PWM_TIMER, s_hw[m].pwm_channel, ccr);
}

static int32_t step_toward(int32_t from, int32_t to, int32_t step)
{
  if (from < to) return ((to - from) > step) ? (from + step) : to;
  if (from > to) return ((from - to) > step) ? (from - step) : to;
  return to;
}

static int32_t abs32(int32_t v)
{
  return (v < 0) ? -v : v;
}

/* One ramp step for one motor. */
static void ramp(MotorId m, uint32_t now)
{
  MotorState *s = &s_st[m];
  int32_t out = s->output;
  int32_t tgt = s->target;

  uint32_t pulses = s_pulses[m];
  if (pulses != s->seen_pulses)
  {
    s->seen_pulses = pulses;    /* the wheel is turning */
    s->last_motion = now;
  }

  if ((out > 0 && tgt <= 0) || (out < 0 && tgt >= 0))
  {
    /* stopping, or the target is the other way: go to 0 first */
    out = step_toward(out, 0, DECEL_STEP);
    if (out == 0)
    {
      s->zero_since = now;
    }
  }
  else if (out == 0)
  {
    if (tgt != 0)
    {
      bool want_forward = (tgt > 0);
      if (want_forward != s->forward)
      {
        /* Change Z/F only when the wheel has stopped: at 0 for
           MOTOR_REVERSE_DELAY_MS and no Signal pulse for as long.
           (Without Signal pulses this is just the time delay.) */
        uint32_t at_zero   = now - s->zero_since;
        bool     no_motion = (now - s->last_motion) >= MOTOR_REVERSE_DELAY_MS;
        if (((at_zero >= MOTOR_REVERSE_DELAY_MS) && no_motion) ||
            (at_zero >= MOTOR_REVERSE_MAX_WAIT_MS))
        {
          s->forward = want_forward;
          write_dir(m, s->forward);
        }
      }
      else
      {
        out = step_toward(0, tgt, ACCEL_STEP);
      }
    }
  }
  else
  {
    /* same direction: speed up with ACCEL, slow down with DECEL */
    int32_t step = (abs32(tgt) > abs32(out)) ? ACCEL_STEP : DECEL_STEP;
    out = step_toward(out, tgt, step);
    if (out == 0)
    {
      s->zero_since = now;
    }
  }

  s->output = out;
  write_pwm(m, out);
}

/* ------------------------------------------------------------------------ */
void Motor_Init(void)
{
  GPIO_InitTypeDef init = {0};

  MOTOR1_EL_GPIO_CLK_ENABLE();
  MOTOR1_DIR_GPIO_CLK_ENABLE();
  MOTOR1_SIG_GPIO_CLK_ENABLE();
  MOTOR2_EL_GPIO_CLK_ENABLE();
  MOTOR2_DIR_GPIO_CLK_ENABLE();
  MOTOR2_SIG_GPIO_CLK_ENABLE();

  uint32_t now = HAL_GetTick();
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    MotorId m = (MotorId)i;
    s_st[i].enabled    = false;
    s_st[i].forward    = true;
    s_st[i].target     = 0;
    s_st[i].output     = 0;
    s_st[i].zero_since = now;
    s_st[i].last_motion = now;
    s_st[i].seen_pulses = 0u;
    s_st[i].hz         = 0u;
    s_st[i].window_start_count = 0u;
    s_pulses[i]        = 0u;

    /* safe levels first (EL = STOP, forward), then make the pins outputs */
    write_el(m, false);
    write_dir(m, true);

    init.Mode  = (MOTOR_CTRL_OPEN_DRAIN != 0) ? GPIO_MODE_OUTPUT_OD : GPIO_MODE_OUTPUT_PP;
    init.Pull  = GPIO_NOPULL;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    init.Pin   = s_hw[i].el_pin;
    HAL_GPIO_Init(s_hw[i].el_port, &init);
    init.Pin   = s_hw[i].dir_pin;
    HAL_GPIO_Init(s_hw[i].dir_port, &init);

    /* Signal: pulse input, interrupt on every rising edge */
    init.Mode  = GPIO_MODE_IT_RISING;
    init.Pull  = GPIO_PULLUP;
    init.Pin   = s_hw[i].sig_pin;
    HAL_GPIO_Init(s_hw[i].sig_port, &init);

    write_pwm(m, 0);
    (void)HAL_TIM_PWM_Start(&MOTOR_PWM_TIMER, s_hw[i].pwm_channel);
  }

  HAL_NVIC_SetPriority(MOTOR1_SIG_EXTI_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(MOTOR1_SIG_EXTI_IRQn);
  HAL_NVIC_SetPriority(MOTOR2_SIG_EXTI_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(MOTOR2_SIG_EXTI_IRQn);

  s_last_ramp = s_last_speed = now;
}

void Motor_SetEnabled(MotorId m, bool enabled)
{
  if (m >= MOTOR_COUNT) return;
  s_st[m].enabled = enabled;
  write_el(m, enabled);
}

bool Motor_IsEnabled(MotorId m)
{
  return (m < MOTOR_COUNT) && s_st[m].enabled;
}

void Motor_SetTarget(MotorId m, int16_t velocity)
{
  if (m >= MOTOR_COUNT) return;
  int32_t v = velocity;
  if (v >  SPEED_LIMIT) v =  SPEED_LIMIT;
  if (v < -SPEED_LIMIT) v = -SPEED_LIMIT;
  s_st[m].target = v;
}

int16_t Motor_GetTarget(MotorId m)
{
  return (m < MOTOR_COUNT) ? (int16_t)s_st[m].target : 0;
}

int16_t Motor_GetOutput(MotorId m)
{
  return (m < MOTOR_COUNT) ? (int16_t)s_st[m].output : 0;
}

bool Motor_IsWaitingToReverse(MotorId m)
{
  if (m >= MOTOR_COUNT) return false;
  const MotorState *s = &s_st[m];
  return (s->output == 0) && (s->target != 0) && ((s->target > 0) != s->forward);
}

void Motor_StopAll(void)
{
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    s_st[i].target = 0;
  }
}

void Motor_EmergencyStop(void)
{
  uint32_t now = HAL_GetTick();
  for (int i = 0; i < (int)MOTOR_COUNT; i++)
  {
    s_st[i].target     = 0;
    s_st[i].output     = 0;
    s_st[i].zero_since = now;   /* wheels may still be turning: wait before reversing */
    write_pwm((MotorId)i, 0);
    Motor_SetEnabled((MotorId)i, false);
  }
}

void Motor_Update(void)
{
  uint32_t now = HAL_GetTick();

  if ((now - s_last_ramp) >= MOTOR_UPDATE_PERIOD_MS)
  {
    s_last_ramp = now;
    for (int i = 0; i < (int)MOTOR_COUNT; i++)
    {
      ramp((MotorId)i, now);
    }
  }

  uint32_t elapsed = now - s_last_speed;
  if (elapsed >= MOTOR_SPEED_WINDOW_MS)
  {
    s_last_speed = now;
    for (int i = 0; i < (int)MOTOR_COUNT; i++)
    {
      uint32_t count = s_pulses[i];
      uint32_t delta = count - s_st[i].window_start_count;
      s_st[i].window_start_count = count;
      s_st[i].hz = (delta * 1000u) / elapsed;
    }
  }
}

uint32_t Motor_GetSignalHz(MotorId m)
{
  return (m < MOTOR_COUNT) ? s_st[m].hz : 0u;
}

uint32_t Motor_GetRpm(MotorId m)
{
  return (m < MOTOR_COUNT) ? (s_st[m].hz * 60u) / (uint32_t)MOTOR_SIGNAL_PULSES_PER_REV : 0u;
}

uint32_t Motor_GetSpeedKmh10(MotorId m)
{
  if (m >= MOTOR_COUNT) return 0u;
  /* km/h = rpm x pi x diameter(m) x 60 / 1000, rpm = Hz x 60 / pulses per rev
     -> km/h x 10 = Hz x diameter(mm) x 0.113097 / pulses per rev */
  uint64_t v = (uint64_t)s_st[m].hz * (uint64_t)WHEEL_DIAMETER_MM * 113097u;
  return (uint32_t)(v / ((uint64_t)MOTOR_SIGNAL_PULSES_PER_REV * 1000000u));
}

uint32_t Motor_GetPulseCount(MotorId m)
{
  return (m < MOTOR_COUNT) ? s_pulses[m] : 0u;
}

const char *Motor_Name(MotorId m)
{
  return (m == MOTOR_1) ? "M1" : (m == MOTOR_2) ? "M2" : "M?";
}

/* ------------------------------------------------------------------------ */
/*  Speed-pulse interrupts. The handler names (EXTI0_IRQHandler, ...) follow  */
/*  from the Signal pin numbers in board_config.h.                            */
/* ------------------------------------------------------------------------ */
static void signal_irq(void)
{
  if ((EXTI->PR & MOTOR1_SIG_GPIO_PIN) != 0u)
  {
    EXTI->PR = MOTOR1_SIG_GPIO_PIN;     /* write 1 to clear */
    s_pulses[MOTOR_1]++;
  }
  if ((EXTI->PR & MOTOR2_SIG_GPIO_PIN) != 0u)
  {
    EXTI->PR = MOTOR2_SIG_GPIO_PIN;
    s_pulses[MOTOR_2]++;
  }
}

void MOTOR1_SIG_EXTI_HANDLER(void)
{
  signal_irq();
}

#if (BOARD_EXTI_GROUP(MOTOR1_SIG_PIN_NUMBER) != BOARD_EXTI_GROUP(MOTOR2_SIG_PIN_NUMBER))
void MOTOR2_SIG_EXTI_HANDLER(void)
{
  signal_irq();
}
#endif
