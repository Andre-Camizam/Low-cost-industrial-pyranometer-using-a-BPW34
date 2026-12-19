#pragma once
// Status codes per channel and system bits.
#include "sensors.h"
#include "irradiance.h"

struct Status {
  uint8_t cG, cLM, cNTC;   // channel codes (see status_codes.h)
  uint8_t cSis;            // system bits
  bool    alarm;           // photodiode fault -> 4-20 mA goes to ~22 mA
};

// Step 1: codes that depend only on voltages (0 / 1 / 2). Resets cSis.
void diagnostics_channelCodes(const SensorData &s, Status &st);

// Step 2: over-range, jump, NTC over-temperature (with hysteresis),
//         thermal gradient, alarm and system bits.
void diagnostics_evaluate(const SensorData &s, const Irradiance &g,
                          bool recentAbnormalReset, bool linkDegraded, Status &st);
