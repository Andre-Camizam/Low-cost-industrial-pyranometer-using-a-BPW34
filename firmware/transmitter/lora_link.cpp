#include "lora_link.h"
#include "config.h"
#include "board_config.h"
#include "device.h"
#include <SPI.h>
#include <RadioLib.h>

static SPIClass spiLoRa(HSPI);
static SX1262   radio(new Module(LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY, spiLoRa));

static volatile bool flagRx = false;
static void IRAM_ATTR setFlag() { flagRx = true; }

static bool          s_ok    = false;
static int           s_fails = 0;
static uint32_t      s_acks  = 0;
static unsigned long s_tRetry = 0;

static int radioBegin() {
  ConfigLoRa_t cfg;
  cfg.frequency       = RADIOLIB_UNIT_MEGA(LORA_FREQ_MHZ);
  cfg.bandwidth       = RADIOLIB_UNIT_KILO(LORA_BW_KHZ);
  cfg.spreadingFactor = LORA_SF;
  cfg.codingRate      = LORA_CR;
  cfg.syncWord        = LORA_SYNC;
  cfg.power           = LORA_PWR;
  cfg.preambleLength  = 8;
  int st = radio.begin(cfg);
  if (st == RADIOLIB_ERR_NONE) {
    radio.setDio2AsRfSwitch(true);
    radio.setDio1Action(setFlag);
  }
  return st;
}

bool lora_init() {
  spiLoRa.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  s_ok = (radioBegin() == RADIOLIB_ERR_NONE);
  return s_ok;
}

bool     lora_ok()           { return s_ok; }
bool     lora_linkDegraded() { return s_fails >= FAILS_LINK || !s_ok; }
uint32_t lora_ackCount()     { return s_acks; }

bool lora_sendWithAck(const char *msg, uint32_t seq) {
  bool ackOk = false;

  if (s_ok) {
    int tries = (s_fails >= FAILS_LINK) ? 1 : MAX_TRIES;   // do not block the loop if the link is down
    String expected = "ACK," + String(seq);

    for (int t = 0; t < tries && !ackOk; t++) {
      device_feedWatchdog();
      int st = radio.transmit(msg);
      Serial.printf("TX: %s (st=%d, intento %d/%d)\n", msg, st, t + 1, tries);
      if (st != RADIOLIB_ERR_NONE) continue;

      flagRx = false;
      radio.startReceive();
      unsigned long t0 = millis();
      while (millis() - t0 < ACK_TIMEOUT_MS) {
        device_feedWatchdog();
        if (flagRx) {
          flagRx = false;
          String ack;
          if (radio.readData(ack) == RADIOLIB_ERR_NONE && ack == expected) {
            ackOk = true;
            s_acks++;
            Serial.printf("RX: %s (RSSI %.0f, SNR %.1f)\n", ack.c_str(), radio.getRSSI(), radio.getSNR());
            break;
          }
          radio.startReceive();
        }
        delay(5);
      }
      radio.standby();
    }

    if (ackOk) {
      s_fails = 0;
    } else {
      s_fails++;
      Serial.printf("AVISO: sin ACK (%d ciclos seguidos)\n", s_fails);
      if (s_fails % FAILS_REINIT == 0) {
        Serial.println("Reiniciando el radio LoRa...");
        s_ok = (radioBegin() == RADIOLIB_ERR_NONE);
      }
    }
  } else if (millis() - s_tRetry > RADIO_RETRY_MS) {
    s_tRetry = millis();
    Serial.println("Reintentando iniciar el radio LoRa...");
    s_ok = (radioBegin() == RADIOLIB_ERR_NONE);
  }
  return ackOk;
}
