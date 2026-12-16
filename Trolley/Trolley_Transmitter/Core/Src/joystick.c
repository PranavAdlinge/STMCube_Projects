/**
  ******************************************************************************
  * @file    joystick.c
  * @brief   Two analog joysticks. See joystick.h.
  *
  *  How the 4 axes are read with ONE ADC conversion slot:
  *  ADC1 is set up by CubeMX (MX_ADC1_Init) with 1 conversion, scan mode off,
  *  software start. Before each reading, adc_convert() points that one slot
  *  at the axis it needs (PA0, PA1, PA3 or PA4), converts once and reads the
  *  result. So the .ioc needs only 1 conversion, even with 4 joystick pins.
  *  Do NOT change ADC1 to 4 conversions / scan mode in CubeMX: this code
  *  would then read wrong values. Joystick_Init() checks this at start-up.
  *  The button pins are plain GPIO (board_config.h), set up here.
  ******************************************************************************
  */
#include "joystick.h"
#include "main.h"
#include "board_config.h"
#include <stdio.h>

extern ADC_HandleTypeDef JOY_ADC_HANDLE;

#define OVERSAMPLE        8u
#define DEBOUNCE_MS       20u
#define AUTO_CENTRE_LIMIT 400   /* measured centre must be this close to the configured one */

typedef struct
{
  uint32_t channel;
  int32_t  min;
  int32_t  centre;
  int32_t  max;
  bool     invert;
} AxisCal;

static AxisCal s_cal[JOY_AXIS_COUNT] =
{
  { JOY1_X_ADC_CHANNEL, JOY1_X_MIN, JOY1_X_CENTRE, JOY1_X_MAX, (JOY1_X_INVERT != 0) },
  { JOY1_Y_ADC_CHANNEL, JOY1_Y_MIN, JOY1_Y_CENTRE, JOY1_Y_MAX, (JOY1_Y_INVERT != 0) },
  { JOY2_X_ADC_CHANNEL, JOY2_X_MIN, JOY2_X_CENTRE, JOY2_X_MAX, (JOY2_X_INVERT != 0) },
  { JOY2_Y_ADC_CHANNEL, JOY2_Y_MIN, JOY2_Y_CENTRE, JOY2_Y_MAX, (JOY2_Y_INVERT != 0) },
};

static bool s_centre_measured = false;

typedef struct
{
  bool     stable;       /* debounced state */
  bool     last_raw;
  uint32_t changed_at;
} Debounce;

static Debounce s_btn[2];

/* ------------------------------------------------------------------------ */
static bool button_raw(GPIO_TypeDef *port, uint16_t pin)
{
  GPIO_PinState s = HAL_GPIO_ReadPin(port, pin);
#if JOY_BUTTON_ACTIVE_LOW
  return s == GPIO_PIN_RESET;
#else
  return s == GPIO_PIN_SET;
#endif
}

static bool debounce(Debounce *d, bool raw, uint32_t now)
{
  if (raw != d->last_raw)
  {
    d->last_raw   = raw;
    d->changed_at = now;
  }
  else if ((now - d->changed_at) >= DEBOUNCE_MS)
  {
    d->stable = raw;
  }
  return d->stable;
}

static uint16_t adc_convert(uint32_t channel)
{
  ADC_ChannelConfTypeDef cfg = {0};
  cfg.Channel      = channel;
  cfg.Rank         = 1;
  cfg.SamplingTime = ADC_SAMPLETIME_480CYCLES;   /* joystick pots are 10 kOhm: long sampling */
  if (HAL_ADC_ConfigChannel(&JOY_ADC_HANDLE, &cfg) != HAL_OK)
  {
    return 0u;
  }

  uint16_t value = 0u;
  if (HAL_ADC_Start(&JOY_ADC_HANDLE) == HAL_OK)
  {
    if (HAL_ADC_PollForConversion(&JOY_ADC_HANDLE, 5u) == HAL_OK)
    {
      value = (uint16_t)HAL_ADC_GetValue(&JOY_ADC_HANDLE);
    }
    (void)HAL_ADC_Stop(&JOY_ADC_HANDLE);
  }
  return value;
}

/* ------------------------------------------------------------------------ */
uint16_t Joystick_ReadRaw(JoyAxis axis)
{
  uint32_t sum = 0u;
  for (uint32_t i = 0; i < OVERSAMPLE; i++)
  {
    sum += adc_convert(s_cal[axis].channel);
  }
  return (uint16_t)(sum / OVERSAMPLE);
}

int16_t Joystick_Normalize(JoyAxis axis, uint16_t raw)
{
  const AxisCal *c = &s_cal[axis];
  int32_t d    = (int32_t)raw - c->centre;
  int32_t mag  = (d < 0) ? -d : d;
  int32_t span = (d >= 0) ? (c->max - c->centre) : (c->centre - c->min);
  int32_t dz   = JOY_DEADZONE;

  if (dz > (span / 2))
  {
    dz = span / 2;          /* keep at least half of the travel usable */
  }
  if (mag <= dz)
  {
    return 0;
  }

  int32_t range = span - dz;
  if (range < 1)
  {
    range = 1;
  }
  int32_t out = ((mag - dz) * JOY_NORM_MAX) / range;
  if (out > JOY_NORM_MAX)
  {
    out = JOY_NORM_MAX;
  }
  if (d < 0)
  {
    out = -out;
  }
  if (c->invert)
  {
    out = -out;
  }
  return (int16_t)out;
}

void Joystick_Read(JoystickState *state)
{
  uint32_t now = HAL_GetTick();

  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    state->raw[a]  = Joystick_ReadRaw((JoyAxis)a);
    state->norm[a] = Joystick_Normalize((JoyAxis)a, state->raw[a]);
  }
  state->btn1 = debounce(&s_btn[0], button_raw(JOY1_BTN_GPIO_PORT, JOY1_BTN_GPIO_PIN), now);
  state->btn2 = debounce(&s_btn[1], button_raw(JOY2_BTN_GPIO_PORT, JOY2_BTN_GPIO_PIN), now);
}

void Joystick_Init(void)
{
  GPIO_InitTypeDef init = {0};

  /* See the top of this file: one conversion, scan off, is required. */
  if ((JOY_ADC_HANDLE.Init.NbrOfConversion != 1u) || (JOY_ADC_HANDLE.Init.ScanConvMode != DISABLE))
  {
    printf("[ADC] ERROR: ADC1 must have 1 conversion and scan mode off "
           "(Trolley_Transmitter.ioc). Joystick values will be wrong.\n");
  }

  JOY1_BTN_GPIO_CLK_ENABLE();
  JOY2_BTN_GPIO_CLK_ENABLE();
  init.Mode  = GPIO_MODE_INPUT;
#if JOY_BUTTON_ACTIVE_LOW
  init.Pull  = GPIO_PULLUP;
#else
  init.Pull  = GPIO_PULLDOWN;
#endif
  init.Speed = GPIO_SPEED_FREQ_LOW;
  init.Pin   = JOY1_BTN_GPIO_PIN;
  HAL_GPIO_Init(JOY1_BTN_GPIO_PORT, &init);
  init.Pin   = JOY2_BTN_GPIO_PIN;
  HAL_GPIO_Init(JOY2_BTN_GPIO_PORT, &init);

  uint32_t now = HAL_GetTick();
  for (int i = 0; i < 2; i++)
  {
    s_btn[i].stable     = false;
    s_btn[i].last_raw   = false;
    s_btn[i].changed_at = now;
  }

#if JOY_AUTO_CENTRE_AT_BOOT
  /* Average 16 readings per axis with the sticks released. Use the result
     only if every axis is near its configured centre (nobody holding a stick). */
  int32_t measured[JOY_AXIS_COUNT];
  bool ok = true;
  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    uint32_t sum = 0u;
    for (int i = 0; i < 16; i++)
    {
      sum += Joystick_ReadRaw((JoyAxis)a);
      HAL_Delay(1);
    }
    measured[a] = (int32_t)(sum / 16u);
    int32_t diff = measured[a] - s_cal[a].centre;
    if ((diff > AUTO_CENTRE_LIMIT) || (diff < -AUTO_CENTRE_LIMIT) ||
        (measured[a] <= s_cal[a].min) || (measured[a] >= s_cal[a].max))
    {
      ok = false;
    }
  }
  if (ok)
  {
    for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
    {
      s_cal[a].centre = measured[a];
    }
    s_centre_measured = true;
  }
#endif
}

uint16_t Joystick_GetCentre(JoyAxis axis)
{
  return (uint16_t)s_cal[axis].centre;
}

bool Joystick_CentreWasMeasured(void)
{
  return s_centre_measured;
}

const char *Joystick_AxisName(JoyAxis axis)
{
  static const char *const names[JOY_AXIS_COUNT] = { "J1 X", "J1 Y", "J2 X", "J2 Y" };
  return (axis < JOY_AXIS_COUNT) ? names[axis] : "?";
}
