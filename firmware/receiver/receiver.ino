// ============================================================
//  PYRANOMETER LoRa - RECEIVER  (LilyGo T3-S3 / SX1262)   FW 4.1
// ============================================================
#include <RadioLib.h>
#include "config.h"
#include "board_config.h"
#include "device.h"
#include "lora_link.h"
#include "serial_output.h"
#include "display_ui.h"
#include "frame.h"
#include "status_codes.h"

static Frame    cur = {};
static uint32_t totalRx = 0, lastN = 0, lost = 0;
static bool     hasData = false, noSignal = false, ackSent = false;
static float    lastRssi = 0;
static unsigned long tLastPacket = 0, tNotice = 0;
static uint8_t  pG = 99, pLM = 99, pNTC = 99, pSis = 99;      // to detect status changes

static void redraw() {
  display_update(cur, hasData, rxlink_ok(), noSignal, lastRssi, ackSent, totalRx, lastN);
}

void setup() {
  Serial.begin(115200);
  display_init();
  bool radioOk = rxlink_init();
  if (!radioOk) Serial.println("# AVISO: error LoRa (se reintenta)");

  display_splash(radioOk);
  delay(1000);
  redraw();

  serial_header();
  tLastPacket = millis();
  device_startWatchdog();
}

void loop() {
  device_feedWatchdog();

  if (rxlink_available()) {
    String msg;
    int r = rxlink_read(msg);

    if (r == RADIOLIB_ERR_NONE) {
      Frame f;
      FrameResult fr = frame_decode(msg.c_str(), f);

      if (fr == FRAME_BAD_CRC) {
        Serial.printf("# CRC erroneo: %s\n", msg.c_str());       // no ACK: the TX retries
      } else if (fr == FRAME_BAD_FORMAT) {
        Serial.printf("# Trama invalida: %s\n", msg.c_str());
      } else {
        bool duplicate = hasData && (f.n == lastN);              // TX retried because the ACK was lost

        if (!duplicate) {
          if (hasData && f.n > lastN + 1) {
            lost += (f.n - lastN - 1);
            Serial.printf("# paquetes perdidos: %lu (total %lu)\n",
                          (unsigned long)(f.n - lastN - 1), (unsigned long)lost);
          }
          lastN = f.n;
          cur = f;
          lastRssi = rxlink_rssi();
          totalRx++;

          if (f.cG != pG || f.cLM != pLM || f.cNTC != pNTC || f.cSis != pSis) {
            serial_status(f);
            pG = f.cG; pLM = f.cLM; pNTC = f.cNTC; pSis = f.cSis;
          }
          serial_row(f, lastRssi, rxlink_snr());
        }

        hasData = true;
        noSignal = false;
        tLastPacket = millis();
        ackSent = rxlink_sendAck(f.n);                           // ACK also for duplicates
      }
    } else if (r == RADIOLIB_ERR_CRC_MISMATCH) {
      Serial.println("# CRC LoRa erroneo");
    }

    rxlink_listen();
    redraw();
  }

  // Link lost: TX off, out of range or radio down
  if (hasData && millis() - tLastPacket > NO_SIGNAL_MS) {
    if (!noSignal) { noSignal = true; redraw(); }
    if (millis() - tNotice > NO_SIGNAL_MS) {
      tNotice = millis();
      Serial.printf("# SIN SENAL: sin paquetes hace %lu s\n", (millis() - tLastPacket) / 1000);
    }
  }

  if (rxlink_maintain(tLastPacket)) redraw();
}
