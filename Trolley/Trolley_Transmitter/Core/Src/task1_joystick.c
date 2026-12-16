/**
  ******************************************************************************
  * @file    task1_joystick.c   (Transmitter, TROLLEY_TASK 1)
  * @brief   Task 1 - Joystick interface and calibration.
  *
  *  Prints the raw ADC value (0..4095) of every axis 10 times per second,
  *  plus the normalised value (-1000..+1000) the remote would use, and keeps
  *  track of the minimum, maximum, centre and noise of every axis.
  *
  *  How to calibrate:
  *   1. Start with both sticks released. The first second measures the
  *      centre and the noise (jitter) of each axis.
  *   2. Slowly move each stick around its full circle a few times
  *      (min / max are recorded).
  *   3. Let the sticks snap back and press 'c' - repeat 5 times. This
  *      measures how far from the centre the springs return the stick.
  *   4. Press 'p': a block of #defines is printed. Paste it into
  *      Core/Inc/board_config.h, section 6, rebuild and check that the
  *      "n" values are 0 at rest, about +1000 / -1000 at the ends, and
  *      positive for FORWARD (Y) and RIGHT (X). If the sign is wrong, set
  *      JOYn_x_INVERT to 1.
  *
  *  Keys:  c = capture centre (sticks released)   r = reset min / max
  *         p = print calibration block            s = pause / resume printing
  *         h = help
  ******************************************************************************
  */
#include "select_task.h"     /* TROLLEY_TASK: the task number for both boards */
#if (TROLLEY_TASK == 1)

#include "trolley_task.h"
#include "app_config.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "console.h"
#include "joystick.h"

#define NOISE_WINDOW_MS   1000u
#define MIN_DEADZONE      60      /* never suggest less than this (raw counts) */

typedef struct
{
  uint16_t min;
  uint16_t max;
  uint16_t centre;          /* last captured centre                          */
  uint16_t centre_lo;       /* lowest / highest of all captured centres      */
  uint16_t centre_hi;
  uint16_t noise_pp;        /* peak-to-peak jitter at rest                   */
  uint8_t  captures;
} AxisStats;

static AxisStats s_ax[JOY_AXIS_COUNT];
static uint32_t  s_last_print;
static bool      s_printing = true;

static void print_help(void)
{
  printf("Keys: c = capture centre (release sticks first), r = reset min/max,\n");
  printf("      p = print calibration block for board_config.h,\n");
  printf("      s = pause/resume, h = help\n");
  printf("Columns: raw ADC value, n = normalised -1000..+1000 (0 inside the dead-zone)\n\n");
}

/* Averages the axes for NOISE_WINDOW_MS with the sticks released:
   centre = mean, noise = max - min seen. */
static void capture_centre(void)
{
  uint32_t sum[JOY_AXIS_COUNT] = {0};
  uint16_t lo[JOY_AXIS_COUNT];
  uint16_t hi[JOY_AXIS_COUNT];
  uint32_t n = 0u;

  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    lo[a] = 0xFFFFu;
    hi[a] = 0u;
  }

  printf("Measuring centre and noise - do not touch the sticks...\n");
  uint32_t start = HAL_GetTick();
  while ((HAL_GetTick() - start) < NOISE_WINDOW_MS)
  {
    for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
    {
      uint16_t v = Joystick_ReadRaw((JoyAxis)a);
      sum[a] += v;
      if (v < lo[a]) lo[a] = v;
      if (v > hi[a]) hi[a] = v;
    }
    n++;
    HAL_Delay(5);
  }

  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    AxisStats *s = &s_ax[a];
    s->centre = (uint16_t)(sum[a] / n);
    if ((s->captures == 0u) || (s->centre < s->centre_lo)) s->centre_lo = s->centre;
    if ((s->captures == 0u) || (s->centre > s->centre_hi)) s->centre_hi = s->centre;
    uint16_t pp = (uint16_t)(hi[a] - lo[a]);
    if (pp > s->noise_pp) s->noise_pp = pp;
    s->captures++;
    printf("  %s centre %4u  noise %3u  (centre spread over %u captures: %u..%u)\n",
           Joystick_AxisName((JoyAxis)a), s->centre, pp, s->captures, s->centre_lo, s->centre_hi);
  }
  printf("\n");
}

static void reset_minmax(void)
{
  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    s_ax[a].min = 0xFFFFu;
    s_ax[a].max = 0u;
  }
}

/* Dead-zone suggestion: half the spread of the return-to-centre positions,
   plus twice the noise, rounded up to a multiple of 10, at least MIN_DEADZONE. */
static uint16_t suggested_deadzone(void)
{
  uint32_t dz = MIN_DEADZONE;
  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    const AxisStats *s = &s_ax[a];
    uint32_t spread = (uint32_t)(s->centre_hi - s->centre_lo);
    uint32_t want = (spread / 2u) + (2u * s->noise_pp) + 10u;
    if (want > dz) dz = want;
  }
  return (uint16_t)(((dz + 9u) / 10u) * 10u);
}

static void print_block(void)
{
  static const char *const def[JOY_AXIS_COUNT] = { "JOY1_X", "JOY1_Y", "JOY2_X", "JOY2_Y" };
  bool complete = true;

  printf("\n/* ---- paste into Core/Inc/board_config.h, section 6 ---- */\n");
  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    const AxisStats *s = &s_ax[a];
    uint16_t mid = (uint16_t)(((uint32_t)s->centre_lo + s->centre_hi) / 2u);
    if ((s->max <= s->min) || (s->min >= mid) || (s->max <= mid))
    {
      complete = false;
    }
    printf("#define %s_MIN              %u\n", def[a], (s->max > s->min) ? s->min : 0u);
    printf("#define %s_CENTRE           %u\n", def[a], mid);
    printf("#define %s_MAX              %u\n", def[a], (s->max > s->min) ? s->max : 4095u);
  }
  printf("#define JOY_DEADZONE            %u\n", suggested_deadzone());
  printf("/* ---- end ---- */\n");
  if (!complete)
  {
    printf("WARNING: some axis was not moved to both ends yet - move every stick around fully.\n");
  }
  printf("\n");
}

void Task_Init(void)
{
  Console_Init();
  Console_PrintBanner("TRANSMITTER", 1, "Joystick interface");
  Joystick_Init();
  printf("Joystick 1: %s button=%s | Joystick 2: %s button=%s\n",
         JOY1_AXIS_PINS_TEXT, BOARD_PIN_NAME(JOY1_BTN), JOY2_AXIS_PINS_TEXT, BOARD_PIN_NAME(JOY2_BTN));
  printf("Centre used for 'n': %s (%u %u %u %u), dead-zone %d\n",
         Joystick_CentreWasMeasured() ? "measured at start-up" : "from board_config.h",
         Joystick_GetCentre(JOY_AXIS_1X), Joystick_GetCentre(JOY_AXIS_1Y),
         Joystick_GetCentre(JOY_AXIS_2X), Joystick_GetCentre(JOY_AXIS_2Y), JOY_DEADZONE);
  print_help();

  reset_minmax();
  capture_centre();
  s_last_print = HAL_GetTick();
}

void Task_Loop(void)
{
  uint32_t now = HAL_GetTick();
  JoystickState js;
  Joystick_Read(&js);

  for (int a = 0; a < (int)JOY_AXIS_COUNT; a++)
  {
    if (js.raw[a] < s_ax[a].min) s_ax[a].min = js.raw[a];
    if (js.raw[a] > s_ax[a].max) s_ax[a].max = js.raw[a];
  }

  int c = Console_GetChar();
  switch (c)
  {
    case 'c': capture_centre(); break;
    case 'r': reset_minmax(); printf("min/max reset\n"); break;
    case 'p': print_block(); break;
    case 's': s_printing = !s_printing; break;
    case 'h':
    case '?': print_help(); break;
    default: break;
  }

  if ((now - s_last_print) >= TASK1_PRINT_PERIOD_MS)
  {
    s_last_print = now;
    Board_LED_Toggle();
    if (s_printing)
    {
      printf("J1 X %4u n%+5d  Y %4u n%+5d  B%c | J2 X %4u n%+5d  Y %4u n%+5d  B%c | "
             "min/max %u-%u %u-%u %u-%u %u-%u\n",
             js.raw[JOY_AXIS_1X], js.norm[JOY_AXIS_1X], js.raw[JOY_AXIS_1Y], js.norm[JOY_AXIS_1Y],
             js.btn1 ? '*' : '-',
             js.raw[JOY_AXIS_2X], js.norm[JOY_AXIS_2X], js.raw[JOY_AXIS_2Y], js.norm[JOY_AXIS_2Y],
             js.btn2 ? '*' : '-',
             s_ax[0].min, s_ax[0].max, s_ax[1].min, s_ax[1].max,
             s_ax[2].min, s_ax[2].max, s_ax[3].min, s_ax[3].max);
    }
  }
}

#endif /* TROLLEY_TASK == 1 */
