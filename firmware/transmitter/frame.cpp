#include "frame.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF
uint16_t crc16(const char *s) {
  uint16_t crc = 0xFFFF;
  while (*s) {
    crc ^= (uint16_t)(uint8_t)(*s++) << 8;
    for (int i = 0; i < 8; i++)
      crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
  }
  return crc;
}

void frame_encode(const Frame &f, char *out, size_t len) {
  char payload[140];
  snprintf(payload, sizeof(payload),
           "G,%lu,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%lu,%lu",
           (unsigned long)f.n,
           (int)roundf(f.gCal * 10), (int)roundf(f.gLin * 10), (int)roundf(f.gComp * 10),
           (int)roundf(f.tempLM * 10), (int)roundf(f.tempNTC * 10),
           f.mvG, f.mvLM, f.mvNTC,
           (int)roundf(f.mA * 100),
           (unsigned)f.cG, (unsigned)f.cLM, (unsigned)f.cNTC, (unsigned)f.cSis,
           (unsigned long)f.resets, (unsigned long)f.uptime);
  snprintf(out, len, "%s*%04X", payload, crc16(payload));
}

FrameResult frame_decode(const char *msg, Frame &f) {
  const char *star = strrchr(msg, '*');
  if (!star || star == msg || strlen(star + 1) != 4) return FRAME_BAD_CRC;

  size_t plen = (size_t)(star - msg);
  char payload[160];
  if (plen >= sizeof(payload)) return FRAME_BAD_CRC;
  memcpy(payload, msg, plen);
  payload[plen] = 0;

  uint16_t rx = (uint16_t)strtol(star + 1, NULL, 16);
  if (crc16(payload) != rx) return FRAME_BAD_CRC;

  unsigned long n, rs, up;
  int gk10, gl10, gc10, tl10, tn10, a, b, c, ma100;
  unsigned int e1, e2, e3, e4;
  int fields = sscanf(payload, "G,%lu,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%lu,%lu",
                      &n, &gk10, &gl10, &gc10, &tl10, &tn10, &a, &b, &c, &ma100,
                      &e1, &e2, &e3, &e4, &rs, &up);
  if (fields != 16) return FRAME_BAD_FORMAT;

  f.n = n;
  f.gCal = gk10 / 10.0f;  f.gLin = gl10 / 10.0f;  f.gComp = gc10 / 10.0f;
  f.tempLM = tl10 / 10.0f;  f.tempNTC = tn10 / 10.0f;
  f.mvG = a;  f.mvLM = b;  f.mvNTC = c;
  f.mA = ma100 / 100.0f;
  f.cG = (uint8_t)e1;  f.cLM = (uint8_t)e2;  f.cNTC = (uint8_t)e3;  f.cSis = (uint8_t)e4;
  f.resets = rs;  f.uptime = up;
  return FRAME_OK;
}
