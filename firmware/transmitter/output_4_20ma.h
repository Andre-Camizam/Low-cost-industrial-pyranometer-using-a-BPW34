#pragma once
// 4-20 mA output generated with PWM + V/I converter (NAMUR NE43 limits).
#include <Arduino.h>

struct Output420 {
  float    mA;
  float    dutyPct;
  uint16_t pwmDuty;
  bool     alarm;
};

void      output420_init();                              // starts in ALARM (~22 mA)
Output420 output420_update(float gCal, bool alarm);
