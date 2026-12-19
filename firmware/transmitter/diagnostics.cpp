#include "diagnostics.h"
#include "config.h"
#include "status_codes.h"
#include <math.h>

static uint8_t codeG(int mv)   { if (mv < MV_MIN_VALID_G)   return 1; if (mv > G_MV_SAT)   return 2; return 0; }
static uint8_t codeLM(int mv)  { if (mv < MV_MIN_VALID_LM)  return 1; if (mv > PIN_MV_SAT) return 2; return 0; }
static uint8_t codeNTC(int mv) { if (mv < MV_MIN_VALID_NTC) return 1; if (mv > PIN_MV_SAT) return 2; return 0; }

void diagnostics_channelCodes(const SensorData &s, Status &st) {
  st.cG   = codeG(s.mvG);
  st.cLM  = codeLM(s.mvLM);
  st.cNTC = codeNTC(s.mvNTC);
  st.cSis = 0;
  st.alarm = false;
}

void diagnostics_evaluate(const SensorData &s, const Irradiance &g,
                          bool recentAbnormalReset, bool linkDegraded, Status &st) {
  bool okLM  = (st.cLM  == 0);
  bool okNTC = (st.cNTC == 0);

  if (recentAbnormalReset) st.cSis |= S_REINICIO;
  if (!okLM)               st.cSis |= S_COMP_DEGR;     // LM35 failed: not compensated

  // Body over-temperature (NTC) with hysteresis. Code 3 is only an alert:
  // it does NOT change the 4-20 mA output.
  static bool overTemp = false;
  if (okNTC) {
    if (!overTemp && s.tempNTC >= BODY_TEMP_ALERT_C)        overTemp = true;
    else if (overTemp && s.tempNTC <= BODY_TEMP_RESET_C)    overTemp = false;
    if (overTemp) st.cNTC = 3;
  } else {
    overTemp = false;
  }

  if (okLM && okNTC && fabsf(s.tempLM - s.tempNTC) > GRAD_T_MAX_C) st.cSis |= S_GRAD_T;

  // Over-range and suspicious jump (only if the photodiode channel has no fault)
  static float gPrev = -1;
  if (st.cG == 0) {
    if (g.cal > G_OVERRANGE) st.cG = 3;
    else if (gPrev >= 0 && fabsf(g.cal - gPrev) > G_JUMP_MAX) st.cG = 4;
  }
  gPrev = (st.cG == 1 || st.cG == 2) ? -1 : g.cal;

  // Only photodiode faults (1, 2) drive the 4-20 mA output to alarm
  st.alarm = (st.cG == 1 || st.cG == 2);
  if (st.alarm) st.cSis |= S_ALARMA_MA;

  if (linkDegraded) st.cSis |= S_LORA;
}
