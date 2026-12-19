#include "display_ui.h"
#include "board_config.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

static Adafruit_SSD1306 display(128, 64, &Wire, -1);
static bool s_ok = false;

bool display_init() {
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(400000);
  Wire.setTimeOut(50);
  s_ok = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (s_ok) { display.setTextColor(SSD1306_WHITE); display.setTextSize(1); }
  return s_ok;
}

void display_splash(bool radioOk) {
  if (!s_ok) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("RECEPTOR LoRa");
  display.println(radioOk ? "Radio OK" : "Radio ERROR");
  display.display();
}

void display_update(const Frame &f, bool hasData, bool radioOk, bool noSignal,
                    float rssi, bool ackSent, uint32_t totalRx, uint32_t lastN) {
  if (!s_ok) return;
  display.clearDisplay();
  display.cp437(true);
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.printf("RX:%lu", (unsigned long)totalRx);
  if (hasData) display.printf(" Rst:%lu", (unsigned long)f.resets);
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  if (!hasData) {
    display.setCursor(0, 25);
    display.println(radioOk ? "Esperando datos..." : "Radio ERROR");
    display.display();
    return;
  }

  display.setTextSize(3);
  display.setCursor(0, 12);
  display.printf("%.0f", f.gCal);
  display.setTextSize(1);
  display.setCursor(86, 14);
  display.print("W/m2");
  display.setCursor(86, 26);
  display.printf("%.1fmA", f.mA);

  display.drawLine(0, 37, 127, 37, SSD1306_WHITE);

  display.setCursor(0, 40);
  if (f.cLM != 0) display.print("LM:ERR ");
  else            display.printf("LM:%.1f ", f.tempLM);
  if (f.cNTC == 1 || f.cNTC == 2) display.print("NTC:ERR");
  else { display.printf("NTC:%.1f", f.tempNTC); display.write(248); display.print("C"); }

  display.setCursor(0, 49);
  display.printf("G:%u L:%u N:%u S:%02u", f.cG, f.cLM, f.cNTC, f.cSis);

  if (noSignal) {
    display.fillRect(0, 56, 128, 8, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(1, 57);
    display.print("SIN SENAL");
    display.setTextColor(SSD1306_WHITE);
  } else if (f.cG == 1 || f.cG == 2) {
    display.fillRect(0, 56, 128, 8, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(1, 57);
    display.printf("ALARMA FOTODIODO %u", f.cG);
    display.setTextColor(SSD1306_WHITE);
  } else if (f.cNTC == 3) {
    display.fillRect(0, 56, 128, 8, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(1, 57);
    display.printf("T CUERPO ALTA %.0fC", f.tempNTC);
    display.setTextColor(SSD1306_WHITE);
  } else {
    display.setCursor(0, 57);
    display.printf("#%lu %.0fdBm %s", (unsigned long)lastN, rssi, ackSent ? "ACK" : "---");
  }
  display.display();
}
