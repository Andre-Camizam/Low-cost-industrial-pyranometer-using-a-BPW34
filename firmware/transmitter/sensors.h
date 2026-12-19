#pragma once
// ADC reading and conversion to temperature.
#include <Arduino.h>

struct SensorData {
  int   mvPinG, mvPinLM, mvPinNTC;   // voltage at the pin
  int   mvG, mvLM, mvNTC;            // real voltage (divider compensated)
  float tempLM, tempNTC;             // degC
};

void       sensors_init();
int        sensors_readPinMv(int pin);   // average of N_SAMPLES readings
SensorData sensors_read();
