#pragma once
// ============================================================
//  Status codes and their text.  SHARED FILE (TX and RX).
//
//  Per-channel codes (0 = OK)
//   Photodiode : 1 no signal | 2 saturated | 3 over-range | 4 suspicious jump
//   LM35       : 1 no signal | 2 saturated / out of scale
//   NTC        : 1 no signal | 2 saturated / out of scale | 3 body over-temperature
//  System code (sum of bits)
// ============================================================
#include <Arduino.h>

#define S_COMP_DEGR   1    // LM35 failed: irradiance NOT compensated (25 C fixed)
#define S_GRAD_T      2    // LM35 - NTC difference too high
#define S_REINICIO    4    // recent abnormal reset (WDT / brownout / panic)
#define S_LORA        8    // LoRa link degraded (no ACK)
#define S_ALARMA_MA   16   // 4-20 mA output in alarm (~22 mA)

const char *status_textPhotodiode(uint8_t c);
const char *status_textLM35(uint8_t c);
const char *status_textNTC(uint8_t c);
void        status_printSystem(Print &out, uint8_t cSis);   // prints " [FLAG] [FLAG]..."
