#pragma once
// ============================================================
//  LoRa frame: build / parse / CRC-16.  SHARED FILE (TX and RX).
//
//  Text frame:
//  G,n,Gcal*10,Glin*10,Gcomp*10,Tlm*10,Tntc*10,mV_G,mV_LM,mV_NTC,
//    mA*100,cG,cLM,cNTC,cSis,resets,uptime_s*HHHH     (HHHH = CRC-16)
// ============================================================
#include <stdint.h>
#include <stddef.h>

struct Frame {
  uint32_t n;                         // packet counter
  float gCal, gLin, gComp;            // W/m2
  float tempLM, tempNTC;              // degC
  int   mvG, mvLM, mvNTC;             // mV (real, divider compensated)
  float mA;                           // output current
  uint8_t cG, cLM, cNTC, cSis;        // status codes
  uint32_t resets, uptime;            // reset counter, seconds
};

enum FrameResult { FRAME_OK, FRAME_BAD_CRC, FRAME_BAD_FORMAT };

uint16_t    crc16(const char *s);                          // CRC-16/CCITT-FALSE
void        frame_encode(const Frame &f, char *out, size_t len);
FrameResult frame_decode(const char *msg, Frame &f);
