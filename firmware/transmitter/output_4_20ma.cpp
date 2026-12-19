#include "output_4_20ma.h"
#include "config.h"

static void writePWM(uint16_t duty) {
  if (duty > 4095) duty = 4095;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_PWM, duty);
#else
  ledcWrite(0, duty);
#endif
}

void output420_init() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_PWM, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_PWM, 0);
#endif
  writePWM(4095);      // alarm until the first valid reading
}

Output420 output420_update(float gCal, bool alarm) {
  Output420 o;
  o.mA = 4.0f + gCal / G_FULL_SCALE * 16.0f;
  if (o.mA > MA_MAX) o.mA = MA_MAX;
  if (o.mA < MA_MIN) o.mA = MA_MIN;
  o.dutyPct = PWM_MIN_PCT + (o.mA - 4.0f) / 16.0f * (PWM_MAX_PCT - PWM_MIN_PCT);

  o.alarm = alarm;
  if (alarm) { o.dutyPct = DUTY_ALARM_PCT; o.mA = MA_ALARM; }   // fault signalled ABOVE range

  o.pwmDuty = (uint16_t)(o.dutyPct / 100.0f * 4095.0f + 0.5f);
  writePWM(o.pwmDuty);
  return o;
}
