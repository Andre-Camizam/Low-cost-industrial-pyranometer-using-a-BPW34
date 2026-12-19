#include "serial_output.h"
#include "status_codes.h"
#include <Arduino.h>

void serial_header() {
  Serial.println("# n,G_cal,G_lin,G_comp,T_LM35,T_NTC,mV_G,mV_LM35,mV_NTC,mA,Est_G,Est_LM35,Est_NTC,Est_SIS,Reinicios,Uptime_s,RSSI,SNR");
}

void serial_row(const Frame &f, float rssi, float snr) {
  Serial.printf("%lu,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%.2f,%u,%u,%u,%u,%lu,%lu,%.0f,%.1f\n",
                (unsigned long)f.n, f.gCal, f.gLin, f.gComp, f.tempLM, f.tempNTC,
                f.mvG, f.mvLM, f.mvNTC, f.mA,
                f.cG, f.cLM, f.cNTC, f.cSis,
                (unsigned long)f.resets, (unsigned long)f.uptime, rssi, snr);
}

void serial_status(const Frame &f) {
  Serial.printf("# FOTODIODO=%u %s | LM35=%u %s | NTC=%u %s\n",
                f.cG, status_textPhotodiode(f.cG),
                f.cLM, status_textLM35(f.cLM),
                f.cNTC, status_textNTC(f.cNTC));
  Serial.printf("# SISTEMA=%u", f.cSis);
  status_printSystem(Serial, f.cSis);
  Serial.println();
}
