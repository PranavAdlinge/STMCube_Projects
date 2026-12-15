/**
  ******************************************************************************
  * @file    radio_config.h
  * @brief   nRF24L01 wireless settings SHARED by the transmitter and the
  *          receiver.
  *
  *          Both boards are built from this one file, so the settings always
  *          match. After changing anything here, rebuild and flash BOTH boards.
  *          (The nRF24 pins are board settings: see each project's
  *          Core/Inc/board_config.h.)
  ******************************************************************************
  */
#ifndef RADIO_CONFIG_H
#define RADIO_CONFIG_H

/* RF channel: frequency = 2400 MHz + RADIO_CHANNEL.
   Allowed 0..125. Example: 76 -> 2476 MHz. If another team uses the same
   channel, or Wi-Fi interferes, pick another one (e.g. 100 or 110). */
#define RADIO_CHANNEL            76

/* Air data rate in kbit/s. Allowed: 250, 1000, 2000.
   250 gives the longest range and is plenty for 50 commands per second. */
#define RADIO_DATA_RATE_KBPS     250

/* Transmit power in dBm. Allowed: -18, -12, -6, 0.
   0 = maximum. With PA+LNA modules (the one with the antenna) a very short
   distance (< 0.5 m on the desk) can overload the receiver: try -12 then. */
#define RADIO_PA_LEVEL_DBM       0

/* 5-byte address of the link ("TRLY1"). Both boards use it. Change it if two
   trolleys run in the same room. */
#define RADIO_ADDRESS            { 'T', 'R', 'L', 'Y', '1' }

/* Automatic retransmission when the receiver does not acknowledge.
   Delay: 250..4000 us in steps of 250 (at 250 kbit/s use at least 500).
   Count: 0..15 retries. */
#define RADIO_RETRY_DELAY_US     750
#define RADIO_RETRY_COUNT        5

/* Payload length in bytes: fixed, both sides. Must equal TROLLEY_PKT_SIZE
   (trolley_protocol.h). Do not change unless the protocol changes. */
#define RADIO_PAYLOAD_SIZE       16

/* How often the transmitter sends a command (ms). 20 ms = 50 packets/s. */
#define RADIO_SEND_PERIOD_MS     20

/* Receiver failsafe: no valid command for this long (ms) = link lost,
   motors are stopped. Must be several times RADIO_SEND_PERIOD_MS. */
#define RADIO_LINK_TIMEOUT_MS    300


/* ---- checks (do not edit) ---------------------------------------------- */
#if (RADIO_CHANNEL < 0) || (RADIO_CHANNEL > 125)
#error "radio_config.h: RADIO_CHANNEL must be 0..125"
#endif
#if (RADIO_DATA_RATE_KBPS != 250) && (RADIO_DATA_RATE_KBPS != 1000) && (RADIO_DATA_RATE_KBPS != 2000)
#error "radio_config.h: RADIO_DATA_RATE_KBPS must be 250, 1000 or 2000"
#endif
#if (RADIO_PA_LEVEL_DBM != -18) && (RADIO_PA_LEVEL_DBM != -12) && (RADIO_PA_LEVEL_DBM != -6) && (RADIO_PA_LEVEL_DBM != 0)
#error "radio_config.h: RADIO_PA_LEVEL_DBM must be -18, -12, -6 or 0"
#endif
#if (RADIO_RETRY_DELAY_US < 250) || (RADIO_RETRY_DELAY_US > 4000) || ((RADIO_RETRY_DELAY_US % 250) != 0)
#error "radio_config.h: RADIO_RETRY_DELAY_US must be 250..4000 in steps of 250"
#endif
#if (RADIO_DATA_RATE_KBPS == 250) && (RADIO_RETRY_DELAY_US < 500)
#error "radio_config.h: at 250 kbit/s RADIO_RETRY_DELAY_US must be at least 500"
#endif
#if (RADIO_RETRY_COUNT < 0) || (RADIO_RETRY_COUNT > 15)
#error "radio_config.h: RADIO_RETRY_COUNT must be 0..15"
#endif
#if (RADIO_PAYLOAD_SIZE != 16)
#error "radio_config.h: RADIO_PAYLOAD_SIZE must be 16 (size of a trolley packet)"
#endif
#if (RADIO_LINK_TIMEOUT_MS < (3 * RADIO_SEND_PERIOD_MS))
#error "radio_config.h: RADIO_LINK_TIMEOUT_MS must be at least 3 x RADIO_SEND_PERIOD_MS"
#endif

#endif /* RADIO_CONFIG_H */
