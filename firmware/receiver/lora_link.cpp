#include "lora_link.h"
#include "config.h"
#include "board_config.h"
#include <SPI.h>
#include <RadioLib.h>

static SPIClass spiLoRa(HSPI);
static SX1262   radio(new Module(LORA_CS, LORA_DIO1, LORA_RST, LORA_BUSY, spiLoRa));

static volatile bool flagRx = false;
static void IRAM_ATTR setFlag() { flagRx = true; }

static bool          s_ok = false;
static float         s_rssi = 0, s_snr = 0;
static unsigned long s_tReinit = 0, s_tRetry = 0;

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
    radio.startReceive();
  }
  return st;
}

bool rxlink_init() {
  spiLoRa.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  s_ok = (radioBegin() == RADIOLIB_ERR_NONE);
  return s_ok;
}

bool  rxlink_ok()        { return s_ok; }
bool  rxlink_available() { return flagRx; }
float rxlink_rssi()      { return s_rssi; }
float rxlink_snr()       { return s_snr; }

int rxlink_read(String &msg) {
  flagRx = false;
  int r = radio.readData(msg);
  if (r == RADIOLIB_ERR_NONE) {
    s_rssi = radio.getRSSI();
    s_snr  = radio.getSNR();
  }
  return r;
}

bool rxlink_sendAck(uint32_t n) {
  delay(ACK_DELAY_MS);
  String ack = "ACK," + String(n);
  return radio.transmit(ack) == RADIOLIB_ERR_NONE;
}

void rxlink_listen() {
  radio.startReceive();
  flagRx = false;                       // avoids reading the "end of TX" as a packet
}

bool rxlink_maintain(unsigned long tLastPacket) {
  bool changed = false;
  if (s_ok && millis() - tLastPacket > RX_REINIT_MS && millis() - s_tReinit > RX_REINIT_MS) {
    s_tReinit = millis();
    Serial.println("# reiniciando radio RX (sin paquetes)");
    s_ok = (radioBegin() == RADIOLIB_ERR_NONE);
    changed = true;
  }
  if (!s_ok && millis() - s_tRetry > RADIO_RETRY_MS) {
    s_tRetry = millis();
    Serial.println("# reintentando iniciar el radio");
    s_ok = (radioBegin() == RADIOLIB_ERR_NONE);
    changed = true;
  }
  return changed;
}
