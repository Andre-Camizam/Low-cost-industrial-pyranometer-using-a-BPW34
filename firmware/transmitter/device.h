#pragma once
// Reset reason, persistent reset counter and watchdog.
#include <Arduino.h>

void     device_init();             // call first in setup()
void     device_startWatchdog();    // call at the END of setup()
void     device_feedWatchdog();
bool     device_abnormalReset();    // WDT, brownout or panic
uint32_t device_resetCount();
int      device_resetReason();
