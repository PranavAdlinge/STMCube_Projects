/**
  ******************************************************************************
  * @file    remote_app.c   (Trolley_Transmitter = the hand-held remote)
  * @brief   The remote program: one joystick drives the trolley.
  *
  *  The real work is in command_tx.c: 50 times per second it reads the
  *  joystick, handles the buttons, turns the stick into left / right wheel
  *  speeds (remote.c) and sends that command by radio. This file adds the
  *  status LED, the terminal output and the joystick check.
  *
  *  Joystick 1 (the driving stick)
  *     forward / back  = speed           left / right = steering
  *     press it down   = ARM / DISARM    (only with the stick let go)
  *  Joystick 2 button  = gear LOW / HIGH (optional)
  *
  *  LED: solid        = ARMED, link OK - the trolley follows the stick
  *       slow blink   = disarmed, link OK
  *       fast blink   = NO LINK (trolley off, out of range, radio module)
  *
  *  Terminal keys: v = verbose (5 lines/s), d = nRF24 registers,
  *                 j = joystick check on/off, h = help
  *  In the joystick check: r = restart min/max, p = print the calibration
  *  block for board_config.h. The remote stays DISARMED during the check.
  ******************************************************************************
  */
#include "app.h"
#include "app_config.h"
#include "main.h"
#include "board_config.h"
#include "board_led.h"
#include "console.h"
#include "nrf24.h"
#include "radio_config.h"
#include "command_tx.h"

static bool     s_verbose;
static bool     s_joy_check;
static uint32_t s_last_print;
static uint16_t s_raw_min[JOY_AXIS_COUNT];
static uint16_t s_raw_max[JOY_AXIS_COUNT];

static void print_help(void)
{
  printf("One joystick: forward/back = speed, left/right = steering (%d %%).\n", STEERING_PERCENT);
  printf("Press joystick 1 down = ARM / DISARM (let go of the stick first).\n");
  printf("Joystick 2 button = gear: LOW %d %%, HIGH %d %%.\n", GEAR_LOW_PERCENT, GEAR_HIGH_PERCENT);
  printf("Keys: v = verbose, d = nRF24 registers, j = joystick check, h = help\n\n");
}

/* ---- joystick check ('j') ------------------------------------------------ */

static void joy_check_reset_min_max(void)
{
  for (int a = 0; a < JOY_AXIS_COUNT; a++)
  {
    s_raw_min[a] = 4095u;
    s_raw_max[a] = 0u;
  }
}

static void joy_check_start(void)
{
  s_joy_check = true;
  Remote_Disarm();
  Remote_AllowArming(false);
  joy_check_reset_min_max();
  printf("\n=== JOYSTICK CHECK (remote disarmed) ===\n");
  printf("Push the stick FORWARD: Y must go to about +1000 and both wheels FWD.\n");
  printf("Push the stick RIGHT:   X must go to about +1000, L FWD and R REV.\n");
  printf("  wrong sign (+/-)   -> set JOY1_X_INVERT / JOY1_Y_INVERT to 1 in board_config.h\n");
  printf("  forward moves X    -> swap JOY1_X_ADC_CHANNEL and JOY1_Y_ADC_CHANNEL\n");
  printf("Move the stick to all edges, then press p for the calibration block.\n");
  printf("Keys: r = restart min/max, p = print calibration, j = leave\n\n");
}

static void joy_check_stop(void)
{
  s_joy_check = false;
  Remote_AllowArming(true);
  printf("=== joystick check off - arming allowed again ===\n\n");
}

static void joy_check_print_calibration(void)
{
  printf("\n/* paste into board_config.h, section 6 */\n");
  printf("#define JOY1_X_MIN              %u\n", s_raw_min[JOY_X]);
  printf("#define JOY1_X_CENTRE           %u\n", Joystick_GetCentre(JOY_X));
  printf("#define JOY1_X_MAX              %u\n", s_raw_max[JOY_X]);
  printf("#define JOY1_Y_MIN              %u\n", s_raw_min[JOY_Y]);
  printf("#define JOY1_Y_CENTRE           %u\n", Joystick_GetCentre(JOY_Y));
  printf("#define JOY1_Y_MAX              %u\n", s_raw_max[JOY_Y]);
  printf("/* centre %s */\n\n", Joystick_CentreWasMeasured()
         ? "measured at power-up (stick must be let go while powering on)"
         : "from board_config.h");
}

static void joy_check_line(const CommandTxCycle *cy)
{
  const JoystickState *js = &cy->sticks;
  for (int a = 0; a < JOY_AXIS_COUNT; a++)
  {
    if (js->raw[a] < s_raw_min[a]) s_raw_min[a] = js->raw[a];
    if (js->raw[a] > s_raw_max[a]) s_raw_max[a] = js->raw[a];
  }

  printf("X raw %4u (%4u..%4u) %+5d | Y raw %4u (%4u..%4u) %+5d | btn %s %s | L %s %4u  R %s %4u\n",
         js->raw[JOY_X], s_raw_min[JOY_X], s_raw_max[JOY_X], js->pos[JOY_X],
         js->raw[JOY_Y], s_raw_min[JOY_Y], s_raw_max[JOY_Y], js->pos[JOY_Y],
         js->arm_button ? "ARM" : "---", js->gear_button ? "GEAR" : "----",
         Trolley_DirName(cy->cmd.left_dir),  cy->cmd.left_speed,
         Trolley_DirName(cy->cmd.right_dir), cy->cmd.right_speed);
}

/* ---- normal output -------------------------------------------------------- */

static void update_led(uint32_t now, bool link_ok)
{
  bool on;
  if (!link_ok)              on = ((now / 100u) % 2u) == 0u;   /* fast blink 5 Hz */
  else if (Remote_IsArmed()) on = true;                        /* solid           */
  else                       on = ((now / 500u) % 2u) == 0u;   /* slow blink 1 Hz */

  if (on) Board_LED_On(); else Board_LED_Off();
}

static void verbose_line(const TrolleyDrive *d)
{
  printf("#%5u V %+5d T %+5d | L %s %4u  R %s %4u | %s\n",
         d->seq, d->velocity, d->turn,
         Trolley_DirName(d->left_dir),  d->left_speed,
         Trolley_DirName(d->right_dir), d->right_speed,
         Remote_IsArmed() ? "ARMED" : "disarmed");
}

static void status_line(const TrolleyDrive *d, bool link_ok)
{
  CommandTxStats st;
  CommandTx_TakeStats(&st);
  uint32_t pct   = (st.sent  > 0u) ? (st.acked * 100u) / st.sent : 0u;
  uint32_t r_x10 = (st.acked > 0u) ? (st.retries * 10u) / st.acked : 0u;

  printf("[remote] %-8s %s gear | link %s %3lu%% (retries %lu.%lu) | L %s %4u  R %s %4u\n",
         Remote_IsArmed() ? "ARMED" : "disarmed",
         Remote_IsHighGear() ? "HIGH" : "LOW ",
         !CommandTx_RadioOk() ? "NO MODULE" : (link_ok ? "OK  " : "LOST"),
         (unsigned long)pct, (unsigned long)(r_x10 / 10u), (unsigned long)(r_x10 % 10u),
         Trolley_DirName(d->left_dir),  d->left_speed,
         Trolley_DirName(d->right_dir), d->right_speed);
}

static void handle_key(int c)
{
  switch (c)
  {
    case 'v': s_verbose = !s_verbose;                     break;
    case 'd': if (CommandTx_RadioOk()) NRF24_PrintDetails(); break;
    case 'j': if (s_joy_check) joy_check_stop(); else joy_check_start(); break;
    case 'r': if (s_joy_check) joy_check_reset_min_max(); break;
    case 'p': if (s_joy_check) joy_check_print_calibration(); break;
    case 'h':
    case '?': print_help();                               break;
    default:                                              break;
  }
}

/* ---- program -------------------------------------------------------------- */

void App_Init(void)
{
  Console_Init();
  Console_PrintBanner("REMOTE (Trolley_Transmitter)");
  if (CommandTx_Init())
  {
    printf("[nRF24] OK, channel %d, %d kbps, %d dBm\n",
           RADIO_CHANNEL, RADIO_DATA_RATE_KBPS, RADIO_PA_LEVEL_DBM);
  }
  else
  {
    printf("[nRF24] module NOT found - check the wires (retrying every 2 s)\n");
  }
  printf("Joystick centre X %u, Y %u (%s).\n",
         Joystick_GetCentre(JOY_X), Joystick_GetCentre(JOY_Y),
         Joystick_CentreWasMeasured() ? "measured at power-up" : "from board_config.h");
  print_help();
  s_last_print = HAL_GetTick();
}

void App_Loop(void)
{
  uint32_t now = HAL_GetTick();

  int c = Console_GetChar();
  if (c >= 0)
  {
    handle_key(c);
  }

  bool link_ok = CommandTx_LinkOk();
  update_led(now, link_ok);

  CommandTxCycle cy;
  if (!CommandTx_Update(&cy))
  {
    return;                  /* not time for the next command yet */
  }
  if (cy.event != REMOTE_EVENT_NONE)
  {
    printf(">>> %s\n", Remote_EventText(cy.event));
  }

  uint32_t period = s_joy_check ? JOYSTICK_CHECK_PERIOD_MS
                  : s_verbose   ? VERBOSE_PRINT_PERIOD_MS
                  :               STATUS_PRINT_PERIOD_MS;
  if ((now - s_last_print) < period)
  {
    return;
  }
  s_last_print = now;

  if (s_joy_check)    joy_check_line(&cy);
  else if (s_verbose) verbose_line(&cy.cmd);
  else                status_line(&cy.cmd, link_ok);
}
