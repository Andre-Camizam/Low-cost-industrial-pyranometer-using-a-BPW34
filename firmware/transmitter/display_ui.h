#pragma once
// OLED screen (transmitter).
#include "sensors.h"
#include "irradiance.h"
#include "diagnostics.h"
#include "output_4_20ma.h"

bool display_init();
void display_splash(bool radioOk, uint8_t pG, uint8_t pLM, uint8_t pNTC);
void display_update(const SensorData &s, const Irradiance &g, const Status &st,
                    const Output420 &out, uint32_t sent, uint32_t acks, bool ackOk);
