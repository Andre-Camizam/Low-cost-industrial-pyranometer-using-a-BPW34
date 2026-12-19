#pragma once
// Irradiance: linear, temperature compensated (LM35 only) and calibrated.
#include "sensors.h"

struct Irradiance {
  float lin;          // (V - Vmin) / K0                       [W/m2]
  float comp;         // lin compensated by LM35 temperature   [W/m2]
  float cal;          // CAL_A * comp + CAL_B, never negative  [W/m2]
  float tempComp;     // temperature used for compensation     [degC]
  float tempFactor;   // 1 + ALPHA * (T - T0)
  int   tempSource;   // 0 = LM35 | 1 = fixed T0 (LM35 failed, not compensated)
};

Irradiance irradiance_compute(const SensorData &s, bool lm35Valid);
