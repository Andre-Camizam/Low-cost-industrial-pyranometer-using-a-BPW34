#include "device.h"
#include "config.h"
#include <Preferences.h>
#include <esp_task_wdt.h>
#include <esp_system.h>

static bool     s_abnormal = false;
static uint32_t s_count    = 0;
static int      s_reason   = 0;

void device_init() {
  esp_reset_reason_t rr = esp_reset_reason();
  s_reason   = (int)rr;
  s_abnormal = (rr == ESP_RST_TASK_WDT || rr == ESP_RST_INT_WDT || rr == ESP_RST_WDT ||
                rr == ESP_RST_PANIC    || rr == ESP_RST_BROWNOUT);

  Preferences prefs;                     // reset counter kept in flash (NVS)
  prefs.begin("pir", false);
  s_count = prefs.getUInt("rst", 0) + 1;
  prefs.putUInt("rst", s_count);
  prefs.end();
}

void device_startWatchdog() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t cfg;
  cfg.timeout_ms     = WDT_TIMEOUT_S * 1000;
  cfg.idle_core_mask = 0;
  cfg.trigger_panic  = true;
  esp_task_wdt_reconfigure(&cfg);
#else
  esp_task_wdt_init(WDT_TIMEOUT_S, true);
#endif
  esp_task_wdt_add(NULL);
}

void     device_feedWatchdog()  { esp_task_wdt_reset(); }
bool     device_abnormalReset() { return s_abnormal; }
uint32_t device_resetCount()    { return s_count; }
int      device_resetReason()   { return s_reason; }
