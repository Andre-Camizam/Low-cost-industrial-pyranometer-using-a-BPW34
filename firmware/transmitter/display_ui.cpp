#include "display_ui.h"
#include "config.h"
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
  if (s_ok) display.setTextColor(SSD1306_WHITE);
  return s_ok;
}

void display_splash(bool radioOk, uint8_t pG, uint8_t pLM, uint8_t pNTC) {
  if (!s_ok) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("TRANSMISOR LoRa");
  display.println(radioOk ? "Radio OK" : "Radio ERROR");
  display.printf("POST G:%u L:%u N:%u\n", pG, pLM, pNTC);
  display.display();
}

void display_update(const SensorData &s, const Irradiance &g, const Status &st,
                    const Output420 &out, uint32_t sent, uint32_t acks, bool ackOk) {
  if (!s_ok) return;
  display.clearDisplay();
  display.cp437(true);
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.printf("TX Env:%lu ACK:%lu", (unsigned long)sent, (unsigned long)acks);
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  display.setTextSize(3);
  display.setCursor(0, 12);
  display.printf("%.0f", g.cal);
  display.setTextSize(1);
  display.setCursor(86, 14);
  display.print("W/m2");
  display.setCursor(86, 26);
  display.printf("%.1fmA", out.mA);

  display.drawLine(0, 37, 127, 37, SSD1306_WHITE);

  display.setCursor(0, 40);
  if (st.cLM != 0) display.print("LM:ERR ");
  else             display.printf("LM:%.1f ", s.tempLM);
  if (st.cNTC == 1 || st.cNTC == 2) display.print("NTC:ERR");
  else { display.printf("NTC:%.1f", s.tempNTC); display.write(248); display.print("C"); }

  display.setCursor(0, 49);
  display.printf("G:%u L:%u N:%u S:%02u", st.cG, st.cLM, st.cNTC, st.cSis);

  if (st.alarm) {
    display.fillRect(0, 56, 128, 8, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(1, 57);
    display.printf("ALARMA %.1f mA", MA_ALARM);
    display.setTextColor(SSD1306_WHITE);
  } else if (st.cNTC == 3) {
    display.fillRect(0, 56, 128, 8, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(1, 57);
    display.printf("T CUERPO ALTA %.0fC", s.tempNTC);
    display.setTextColor(SSD1306_WHITE);
  } else {
    display.setCursor(0, 57);
    display.printf("ACK:%s", ackOk ? "OK" : "---");
  }
  display.display();
}
