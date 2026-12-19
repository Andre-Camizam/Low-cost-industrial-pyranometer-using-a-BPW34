// ============================================================
//  PYRANOMETER LoRa - TRANSMITTER  (LilyGo T3-S3 / SX1262)   FW 4.1
// ============================================================
#include "config.h"
#include "board_config.h"
#include "device.h"
#include "sensors.h"
#include "irradiance.h"
#include "diagnostics.h"
#include "output_4_20ma.h"
#include "lora_link.h"
#include "display_ui.h"
#include "frame.h"
#include "status_codes.h"

static uint32_t      counter = 0;
static unsigned long tLast   = 0;

static void printDebug(const SensorData &s, const Irradiance &g, const Status &st, const Output420 &o) {
  const char *src[] = { "LM35", "T0 fijo (sin compensar)" };
  Serial.println("---------------------------------");
  Serial.printf("Fotodiodo: pin %d -> %d mV | cod %u (%s)\n", s.mvPinG, s.mvG, st.cG, status_textPhotodiode(st.cG));
  Serial.printf("LM35     : pin %d -> %d mV | %.2f C | cod %u (%s)\n", s.mvPinLM, s.mvLM, s.tempLM, st.cLM, status_textLM35(st.cLM));
  Serial.printf("NTC      : pin %d -> %d mV | %.2f C | cod %u (%s)\n", s.mvPinNTC, s.mvNTC, s.tempNTC, st.cNTC, status_textNTC(st.cNTC));
  Serial.printf("T comp = %.2f C (%s) | factor = %.4f\n", g.tempComp, src[g.tempSource], g.tempFactor);
  Serial.printf("G_lin = %.1f | G_comp = %.1f | G_CAL = %.1f W/m2\n", g.lin, g.comp, g.cal);
  Serial.printf("Salida: %.2f mA | duty %.2f %%%s\n", o.mA, o.dutyPct, o.alarm ? "  *** ALARMA ***" : "");
  Serial.printf("SISTEMA = %u", st.cSis);
  status_printSystem(Serial, st.cSis);
  Serial.println();
}

void setup() {
  Serial.begin(115200);

  device_init();
  display_init();
  sensors_init();
  output420_init();                       // starts in alarm until the first valid reading
  bool radioOk = lora_init();

  Serial.printf("\n=== %s | FW %s | Calibracion: %s ===\n", ID_EQUIPO, FW_VERSION, FECHA_CAL);
  Serial.printf("G_cal = %.4f * G_comp + (%.3f)\n", CAL_A, CAL_B);
  Serial.printf("Alerta cuerpo (NTC): %.0f C (se borra a %.0f C)\n", BODY_TEMP_ALERT_C, BODY_TEMP_RESET_C);
  Serial.printf("Reinicios: %lu | motivo: %d%s\n", (unsigned long)device_resetCount(),
                device_resetReason(), device_abnormalReset() ? "  (ANORMAL)" : "");
  if (!radioOk) Serial.println("AVISO: error LoRa (se sigue midiendo; se reintenta)");

  // Power-on self test
  SensorData s = sensors_read();
  Status p;
  diagnostics_channelCodes(s, p);
  Serial.printf("POST: G=%d mV (cod %u) | LM35=%d mV (cod %u) | NTC=%d mV (cod %u) | LoRa=%s\n",
                s.mvG, p.cG, s.mvLM, p.cLM, s.mvNTC, p.cNTC, radioOk ? "OK" : "ERROR");
  display_splash(radioOk, p.cG, p.cLM, p.cNTC);
  delay(2000);

  device_startWatchdog();
}

void loop() {
  device_feedWatchdog();
  if (millis() - tLast < PERIOD_MS) return;
  tLast = millis();

  // 1) Measure and diagnose
  SensorData s = sensors_read();
  Status st;
  diagnostics_channelCodes(s, st);

  // 2) Irradiance (compensation with LM35 only)
  Irradiance g = irradiance_compute(s, st.cLM == 0);

  // 3) Final diagnostics (over-range, jump, NTC alert, alarm, link)
  bool recentReset = device_abnormalReset() && counter < RECENT_RESET_CYCLES;
  diagnostics_evaluate(s, g, recentReset, lora_linkDegraded(), st);

  // 4) 4-20 mA output
  Output420 out = output420_update(g.cal, st.alarm);

  printDebug(s, g, st, out);

  // 5) Frame with CRC-16, send and wait for ACK
  counter++;
  Frame f;
  f.n = counter;
  f.gCal = g.cal;  f.gLin = g.lin;  f.gComp = g.comp;
  f.tempLM = s.tempLM;  f.tempNTC = s.tempNTC;
  f.mvG = s.mvG;  f.mvLM = s.mvLM;  f.mvNTC = s.mvNTC;
  f.mA = out.mA;
  f.cG = st.cG;  f.cLM = st.cLM;  f.cNTC = st.cNTC;  f.cSis = st.cSis;
  f.resets = device_resetCount();
  f.uptime = millis() / 1000UL;

  char msg[160];
  frame_encode(f, msg, sizeof(msg));
  bool ackOk = lora_sendWithAck(msg, counter);

  // 6) Screen
  display_update(s, g, st, out, counter, lora_ackCount(), ackOk);
}
