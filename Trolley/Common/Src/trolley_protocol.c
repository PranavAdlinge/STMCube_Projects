/**
  ******************************************************************************
  * @file    trolley_protocol.c
  * @brief   Encode / decode / validate trolley radio packets.
  *          Format: see trolley_protocol.h.
  ******************************************************************************
  */
#include "trolley_protocol.h"
#include "radio_config.h"
#include <string.h>

#if (RADIO_PAYLOAD_SIZE != TROLLEY_PKT_SIZE)
#error "RADIO_PAYLOAD_SIZE (radio_config.h) must equal TROLLEY_PKT_SIZE"
#endif

#define PING_PATTERN_FIRST  8u
#define PING_PATTERN_LAST   14u
#define CRC_INDEX           15u

static void put_u16(uint8_t *p, uint16_t v)
{
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)(v >> 8);
}

static uint16_t get_u16(const uint8_t *p)
{
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void put_u32(uint8_t *p, uint32_t v)
{
  p[0] = (uint8_t)(v & 0xFFu);
  p[1] = (uint8_t)((v >> 8) & 0xFFu);
  p[2] = (uint8_t)((v >> 16) & 0xFFu);
  p[3] = (uint8_t)(v >> 24);
}

static uint32_t get_u32(const uint8_t *p)
{
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

uint8_t Trolley_Crc8(const uint8_t *data, uint32_t len)
{
  uint8_t crc = 0x00u;
  for (uint32_t i = 0; i < len; i++)
  {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8u; b++)
    {
      crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0x07u) : (uint8_t)(crc << 1);
    }
  }
  return crc;
}

void Trolley_EncodePing(const TrolleyPing *ping, uint8_t out[TROLLEY_PKT_SIZE])
{
  memset(out, 0, TROLLEY_PKT_SIZE);
  out[0] = TROLLEY_PKT_MAGIC;
  out[1] = (uint8_t)TROLLEY_PKT_PING;
  put_u16(&out[2], ping->seq);
  put_u32(&out[4], ping->uptime_ms);
  for (uint32_t i = PING_PATTERN_FIRST; i <= PING_PATTERN_LAST; i++)
  {
    out[i] = (uint8_t)(ping->seq + i);
  }
  out[CRC_INDEX] = Trolley_Crc8(out, CRC_INDEX);
}

void Trolley_EncodeDrive(const TrolleyDrive *d, uint8_t out[TROLLEY_PKT_SIZE])
{
  memset(out, 0, TROLLEY_PKT_SIZE);
  out[0] = TROLLEY_PKT_MAGIC;
  out[1] = (uint8_t)TROLLEY_PKT_DRIVE;
  put_u16(&out[2], d->seq);
  put_u16(&out[4], (uint16_t)d->velocity);
  put_u16(&out[6], (uint16_t)d->turn);
  put_u16(&out[8], d->left_speed);
  out[10] = d->left_dir;
  put_u16(&out[11], d->right_speed);
  out[13] = d->right_dir;
  out[14] = d->flags;
  out[CRC_INDEX] = Trolley_Crc8(out, CRC_INDEX);
}

static bool speed_dir_valid(uint16_t speed, uint8_t dir)
{
  if (speed > TROLLEY_SPEED_MAX)       return false;
  if (dir > (uint8_t)TROLLEY_DIR_REVERSE) return false;
  /* STOP exactly when the speed is 0 */
  if ((speed == 0u) != (dir == (uint8_t)TROLLEY_DIR_STOP)) return false;
  return true;
}

TrolleyDecodeResult Trolley_Decode(const uint8_t in[TROLLEY_PKT_SIZE],
                                   TrolleyPacketType *type,
                                   TrolleyPing *ping,
                                   TrolleyDrive *drive)
{
  if (in[0] != TROLLEY_PKT_MAGIC)
  {
    return TROLLEY_DECODE_BAD_MAGIC;
  }
  if (Trolley_Crc8(in, CRC_INDEX) != in[CRC_INDEX])
  {
    return TROLLEY_DECODE_BAD_CRC;
  }

  if (in[1] == (uint8_t)TROLLEY_PKT_PING)
  {
    uint16_t seq = get_u16(&in[2]);
    for (uint32_t i = PING_PATTERN_FIRST; i <= PING_PATTERN_LAST; i++)
    {
      if (in[i] != (uint8_t)(seq + i))
      {
        return TROLLEY_DECODE_BAD_VALUE;
      }
    }
    if (type != NULL) *type = TROLLEY_PKT_PING;
    if (ping != NULL)
    {
      ping->seq       = seq;
      ping->uptime_ms = get_u32(&in[4]);
    }
    return TROLLEY_DECODE_OK;
  }

  if (in[1] == (uint8_t)TROLLEY_PKT_DRIVE)
  {
    TrolleyDrive d;
    d.seq         = get_u16(&in[2]);
    d.velocity    = (int16_t)get_u16(&in[4]);
    d.turn        = (int16_t)get_u16(&in[6]);
    d.left_speed  = get_u16(&in[8]);
    d.left_dir    = in[10];
    d.right_speed = get_u16(&in[11]);
    d.right_dir   = in[13];
    d.flags       = in[14];

    if ((d.velocity < -TROLLEY_SPEED_MAX) || (d.velocity > TROLLEY_SPEED_MAX) ||
        (d.turn     < -TROLLEY_SPEED_MAX) || (d.turn     > TROLLEY_SPEED_MAX) ||
        !speed_dir_valid(d.left_speed, d.left_dir) ||
        !speed_dir_valid(d.right_speed, d.right_dir) ||
        ((d.flags & 0xF0u) != 0u))
    {
      return TROLLEY_DECODE_BAD_VALUE;
    }
    if (type != NULL)  *type = TROLLEY_PKT_DRIVE;
    if (drive != NULL) *drive = d;
    return TROLLEY_DECODE_OK;
  }

  return TROLLEY_DECODE_BAD_TYPE;
}

void Trolley_VelocityToSpeedDir(int16_t velocity, uint16_t *speed, uint8_t *dir)
{
  int32_t v = velocity;
  if (v >  TROLLEY_SPEED_MAX) v =  TROLLEY_SPEED_MAX;
  if (v < -TROLLEY_SPEED_MAX) v = -TROLLEY_SPEED_MAX;

  if (v > 0)
  {
    *speed = (uint16_t)v;
    *dir   = (uint8_t)TROLLEY_DIR_FORWARD;
  }
  else if (v < 0)
  {
    *speed = (uint16_t)(-v);
    *dir   = (uint8_t)TROLLEY_DIR_REVERSE;
  }
  else
  {
    *speed = 0u;
    *dir   = (uint8_t)TROLLEY_DIR_STOP;
  }
}

int16_t Trolley_SpeedDirToVelocity(uint16_t speed, uint8_t dir)
{
  if (speed > TROLLEY_SPEED_MAX) speed = TROLLEY_SPEED_MAX;
  if (dir == (uint8_t)TROLLEY_DIR_FORWARD) return (int16_t)speed;
  if (dir == (uint8_t)TROLLEY_DIR_REVERSE) return (int16_t)(-(int16_t)speed);
  return 0;
}

const char *Trolley_DirName(uint8_t dir)
{
  switch (dir)
  {
    case TROLLEY_DIR_FORWARD: return "FWD ";
    case TROLLEY_DIR_REVERSE: return "REV ";
    case TROLLEY_DIR_STOP:    return "STOP";
    default:                  return "????";
  }
}

const char *Trolley_DecodeResultName(TrolleyDecodeResult r)
{
  switch (r)
  {
    case TROLLEY_DECODE_OK:        return "OK";
    case TROLLEY_DECODE_BAD_MAGIC: return "bad magic byte";
    case TROLLEY_DECODE_BAD_CRC:   return "bad CRC";
    case TROLLEY_DECODE_BAD_TYPE:  return "unknown packet type";
    case TROLLEY_DECODE_BAD_VALUE: return "value out of range";
    default:                       return "?";
  }
}
