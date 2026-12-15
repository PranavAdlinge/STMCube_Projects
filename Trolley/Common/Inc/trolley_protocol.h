/**
  ******************************************************************************
  * @file    trolley_protocol.h
  * @brief   Radio packet format shared by the transmitter (joysticks) and the
  *          receiver (motors). One packet = 16 bytes = one nRF24 payload.
  *
  *  DRIVE packet (Task 4 / Task 5), sent every RADIO_SEND_PERIOD_MS:
  *    byte  0      magic 0xA5
  *    byte  1      type  = TROLLEY_PKT_DRIVE (2)
  *    bytes 2..3   seq          uint16, +1 per packet (lost packets show as gaps)
  *    bytes 4..5   velocity     int16  -1000..+1000  trolley forward(+)/back(-) demand
  *    bytes 6..7   turn         int16  -1000..+1000  right(+)/left(-) demand
  *    bytes 8..9   left_speed   uint16 0..1000       left motor speed (per mille)
  *    byte  10     left_dir     0 STOP, 1 FORWARD, 2 REVERSE
  *    bytes 11..12 right_speed  uint16 0..1000
  *    byte  13     right_dir    0 STOP, 1 FORWARD, 2 REVERSE
  *    byte  14     flags        bit0 ARMED, bit1 joystick-1 button,
  *                              bit2 joystick-2 button, bit3 HIGH gear
  *    byte  15     CRC-8 (poly 0x07) of bytes 0..14
  *
  *  PING packet (Task 2 link test):
  *    byte 0 magic, byte 1 type = TROLLEY_PKT_PING (1), bytes 2..3 seq,
  *    bytes 4..7 transmitter uptime (ms), bytes 8..14 test pattern
  *    (seq + i), byte 15 CRC-8.
  *
  *  All multi-byte values are little-endian.
  *  "speed" is 0..1000 per mille (1000 = 100 %); "velocity" is the signed
  *  version (speed with the direction as its sign).
  ******************************************************************************
  */
#ifndef TROLLEY_PROTOCOL_H
#define TROLLEY_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define TROLLEY_PKT_SIZE        16u
#define TROLLEY_PKT_MAGIC       0xA5u
#define TROLLEY_SPEED_MAX       1000

typedef enum
{
  TROLLEY_PKT_PING  = 1,
  TROLLEY_PKT_DRIVE = 2
} TrolleyPacketType;

typedef enum
{
  TROLLEY_DIR_STOP    = 0,
  TROLLEY_DIR_FORWARD = 1,
  TROLLEY_DIR_REVERSE = 2
} TrolleyDir;

#define TROLLEY_FLAG_ARMED      0x01u
#define TROLLEY_FLAG_BTN1       0x02u
#define TROLLEY_FLAG_BTN2       0x04u
#define TROLLEY_FLAG_GEAR_HIGH  0x08u

typedef struct
{
  uint16_t seq;
  uint32_t uptime_ms;
} TrolleyPing;

typedef struct
{
  uint16_t seq;
  int16_t  velocity;      /* -1000..+1000 */
  int16_t  turn;          /* -1000..+1000 */
  uint16_t left_speed;    /* 0..1000 */
  uint8_t  left_dir;      /* TrolleyDir */
  uint16_t right_speed;   /* 0..1000 */
  uint8_t  right_dir;     /* TrolleyDir */
  uint8_t  flags;         /* TROLLEY_FLAG_* */
} TrolleyDrive;

typedef enum
{
  TROLLEY_DECODE_OK = 0,
  TROLLEY_DECODE_BAD_MAGIC,
  TROLLEY_DECODE_BAD_CRC,
  TROLLEY_DECODE_BAD_TYPE,
  TROLLEY_DECODE_BAD_VALUE     /* fields out of range / inconsistent */
} TrolleyDecodeResult;

void Trolley_EncodePing(const TrolleyPing *ping, uint8_t out[TROLLEY_PKT_SIZE]);
void Trolley_EncodeDrive(const TrolleyDrive *drive, uint8_t out[TROLLEY_PKT_SIZE]);

/* Checks magic, CRC, type and value ranges. On TROLLEY_DECODE_OK, *type says
   which of *ping / *drive was filled (either pointer may be NULL). */
TrolleyDecodeResult Trolley_Decode(const uint8_t in[TROLLEY_PKT_SIZE],
                                   TrolleyPacketType *type,
                                   TrolleyPing *ping,
                                   TrolleyDrive *drive);

/* signed velocity (-1000..+1000) <-> speed (0..1000) + direction */
void    Trolley_VelocityToSpeedDir(int16_t velocity, uint16_t *speed, uint8_t *dir);
int16_t Trolley_SpeedDirToVelocity(uint16_t speed, uint8_t dir);

uint8_t     Trolley_Crc8(const uint8_t *data, uint32_t len);
const char *Trolley_DirName(uint8_t dir);
const char *Trolley_DecodeResultName(TrolleyDecodeResult r);

#ifdef __cplusplus
}
#endif

#endif /* TROLLEY_PROTOCOL_H */
