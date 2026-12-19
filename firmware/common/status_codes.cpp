#include "status_codes.h"

const char *status_textPhotodiode(uint8_t c) {
  switch (c) {
    case 0: return "OK";
    case 1: return "SIN SENAL (cable abierto/corto/ADC caido)";
    case 2: return "SATURADO";
    case 3: return "SOBRERANGO (salida limitada a 20.5 mA)";
    case 4: return "SALTO SOSPECHOSO";
    default: return "?";
  }
}

const char *status_textLM35(uint8_t c) {
  switch (c) {
    case 0: return "OK";
    case 1: return "SIN SENAL";
    case 2: return "SATURADO/FUERA DE ESCALA";
    default: return "?";
  }
}

const char *status_textNTC(uint8_t c) {
  switch (c) {
    case 0: return "OK";
    case 1: return "SIN SENAL";
    case 2: return "SATURADO/FUERA DE ESCALA";
    case 3: return "SOBRETEMPERATURA DEL CUERPO (>=80 C)";
    default: return "?";
  }
}

void status_printSystem(Print &out, uint8_t cSis) {
  if (cSis == 0) out.print(" OK");
  if (cSis & S_COMP_DEGR) out.print(" [SIN_COMPENSAR_LM35_FALLO]");
  if (cSis & S_GRAD_T)    out.print(" [GRADIENTE_TERMICO]");
  if (cSis & S_REINICIO)  out.print(" [REINICIO_ANORMAL]");
  if (cSis & S_LORA)      out.print(" [LORA_TX_SIN_ACK]");
  if (cSis & S_ALARMA_MA) out.print(" [SALIDA_4-20_EN_ALARMA]");
}
