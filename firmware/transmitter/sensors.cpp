#include "sensors.h"
#include "config.h"

void sensors_init() {
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_ADC_G,   ADC_11db);
  analogSetPinAttenuation(PIN_ADC_LM,  ADC_11db);
  analogSetPinAttenuation(PIN_ADC_NTC, ADC_11db);
}

int sensors_readPinMv(int pin) {
  uint32_t sum = 0;
  for (int i = 0; i < N_SAMPLES; i++) {
    sum += analogReadMilliVolts(pin);
    delayMicroseconds(200);
  }
  return sum / N_SAMPLES;
}

// Linear scale: vmin -> 0 | V_MAX_MV -> maxValue
static float linearScale(float mv, float vmin, float maxValue) {
  return (mv - vmin) / (V_MAX_MV - vmin) * maxValue;
}

SensorData sensors_read() {
  SensorData s;
  s.mvPinG   = sensors_readPinMv(PIN_ADC_G);
  s.mvPinLM  = sensors_readPinMv(PIN_ADC_LM);
  s.mvPinNTC = sensors_readPinMv(PIN_ADC_NTC);
  s.mvG   = (int)(s.mvPinG   * DIV_FACTOR_G);
  s.mvLM  = (int)(s.mvPinLM  * DIV_FACTOR_LM);
  s.mvNTC = (int)(s.mvPinNTC * DIV_FACTOR_NTC);
  s.tempLM  = linearScale(s.mvLM,  V_MIN_MV,     T_LM_MAX);
  s.tempNTC = linearScale(s.mvNTC, V_MIN_NTC_MV, T_NTC_MAX);
  return s;
}
