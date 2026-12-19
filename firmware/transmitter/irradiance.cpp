#include "irradiance.h"
#include "config.h"

Irradiance irradiance_compute(const SensorData &s, bool lm35Valid) {
  Irradiance g;
  float vNet = (s.mvG - V_MIN_MV) / 1000.0f;
  if (vNet < 0) vNet = 0;

  // Compensation uses ONLY the LM35. If it fails: fixed T0 (no compensation).
  g.tempSource = lm35Valid ? 0 : 1;
  g.tempComp   = lm35Valid ? s.tempLM : T0_C;
  g.tempFactor = 1.0f + ALPHA * (g.tempComp - T0_C);

  g.lin  = vNet / K0;
  g.comp = vNet / (K0 * g.tempFactor * F0);
  g.cal  = CAL_A * g.comp + CAL_B;
  if (g.cal < 0) g.cal = 0;
  return g;
}
