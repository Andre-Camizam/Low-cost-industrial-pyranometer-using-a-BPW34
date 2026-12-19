#pragma once
// OLED screen (receiver).
#include "frame.h"

bool display_init();
void display_splash(bool radioOk);
void display_update(const Frame &f, bool hasData, bool radioOk, bool noSignal,
                    float rssi, bool ackSent, uint32_t totalRx, uint32_t lastN);
