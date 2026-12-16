/**
  ******************************************************************************
  * @file    app_config.h   (Trolley_Transmitter = the hand-held remote)
  * @brief   How the remote behaves: one-joystick driving, steering, gears,
  *          safety and terminal output.
  *
  *          Pins and joystick calibration are in board_config.h. Radio
  *          settings shared with the trolley: Trolley/Common/Inc/radio_config.h.
  ******************************************************************************
  */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ============================================================================
 *  1. DRIVING WITH ONE JOYSTICK
 * ============================================================================
 *  Joystick 1 does everything: forward/back (Y) = speed, left/right (X) =
 *  steering. The trolley steers by running its two wheels at different
 *  speeds (the front swivel wheels just follow):
 *
 *      stick                left wheel           right wheel
 *      forward              forward              forward        straight
 *      forward + right      forward, faster      forward, slower  curve right
 *      right only           forward              backward       turn on the spot
 *      back                 backward             backward       straight back
 *      back + right         backward, faster     backward, slower (car-like)
 *  and the same mirrored for left.
 *
 *  STEERING_PERCENT: how strong the steering is, percent of full speed
 *  (10..100). Lower = wider curves and slower turning on the spot.
 */
#define STEERING_PERCENT        60

/* SPIN_ON_SPOT: when may the two wheels run in opposite directions
   (= turning on the spot)?
     SPIN_ONLY_WHEN_STOPPED : only with the stick fully left or right (no
                              forward/back). While driving, the inside wheel
                              slows down, at most to 0. Smooth; recommended.
     SPIN_NEVER             : never. Stick fully left/right does nothing.
     SPIN_ANY_TIME          : also while driving slowly; the inside wheel may
                              reverse (it first stops and waits 3 s on the
                              trolley, so this feels jerky). */
#define SPIN_NEVER              0
#define SPIN_ONLY_WHEN_STOPPED  1
#define SPIN_ANY_TIME           2

#define SPIN_ON_SPOT            SPIN_ONLY_WHEN_STOPPED

/* Steering while reversing:
     1 = like a car: stick back + right swings the BACK of the trolley to the
         right
     0 = like a robot: stick right always turns the trolley clockwise (seen
         from above), forward or backward */
#define REVERSE_STEERING_LIKE_CAR  1

/* Speed limit of the two gears, percent (10..100). Joystick 2's button
   switches gear. LOW 40 % is about 10 km/h, HIGH 100 % about 26 km/h.
   The remote starts in LOW gear unless START_IN_HIGH_GEAR is 1. */
#define GEAR_LOW_PERCENT        40
#define GEAR_HIGH_PERCENT       100
#define START_IN_HIGH_GEAR      0

/* ============================================================================
 *  2. SAFETY
 * ============================================================================
 *  The remote starts DISARMED: the trolley keeps its motors off.
 *  Release the stick, then press it down (joystick 1 button) to ARM.
 *  Release the stick, then press it down again to DISARM.
 *  The button is IGNORED while the stick is pushed in any direction, so
 *  pressing down by accident while driving does nothing. To stop quickly:
 *  let go of the stick (the trolley stops), or press KEY on the trolley.
 *
 *  DISARM_ON_LINK_LOSS_MS: if the trolley confirms no command for this long
 *  (ms), the remote disarms itself, so the trolley does not drive off on its
 *  own when the link comes back. 0 = never.
 */
#define DISARM_ON_LINK_LOSS_MS  1000

/* ============================================================================
 *  3. TERMINAL OUTPUT
 * ============================================================================ */
#define STATUS_PRINT_PERIOD_MS     1000    /* status line, 1 line/s              */
#define VERBOSE_PRINT_PERIOD_MS    200     /* 'v' key: every command, 5 lines/s  */
#define JOYSTICK_CHECK_PERIOD_MS   200     /* 'j' key: joystick check, 5 lines/s */


/* ---- checks (do not edit) ---------------------------------------------- */
#if (STEERING_PERCENT < 10) || (STEERING_PERCENT > 100)
#error "app_config.h: STEERING_PERCENT must be 10..100"
#endif
#if (SPIN_ON_SPOT != SPIN_NEVER) && (SPIN_ON_SPOT != SPIN_ONLY_WHEN_STOPPED) && (SPIN_ON_SPOT != SPIN_ANY_TIME)
#error "app_config.h: SPIN_ON_SPOT must be SPIN_NEVER, SPIN_ONLY_WHEN_STOPPED or SPIN_ANY_TIME"
#endif
#if (REVERSE_STEERING_LIKE_CAR != 0) && (REVERSE_STEERING_LIKE_CAR != 1)
#error "app_config.h: REVERSE_STEERING_LIKE_CAR must be 0 or 1"
#endif
#if (GEAR_LOW_PERCENT < 10) || (GEAR_LOW_PERCENT > 100) || (GEAR_HIGH_PERCENT < 10) || (GEAR_HIGH_PERCENT > 100)
#error "app_config.h: GEAR_LOW_PERCENT and GEAR_HIGH_PERCENT must be 10..100"
#endif
#if (START_IN_HIGH_GEAR != 0) && (START_IN_HIGH_GEAR != 1)
#error "app_config.h: START_IN_HIGH_GEAR must be 0 or 1"
#endif
#if (DISARM_ON_LINK_LOSS_MS < 0)
#error "app_config.h: DISARM_ON_LINK_LOSS_MS must be 0 or more"
#endif

#endif /* APP_CONFIG_H */
