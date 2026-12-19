#pragma once
// ============================================================
//  RECEIVER configuration
// ============================================================
#define FW_VERSION          "4.1"

#define NO_SIGNAL_MS        10000    // no packets for 10 s -> "SIN SENAL"
#define RX_REINIT_MS        60000    // no packets for 60 s -> restart radio
#define RADIO_RETRY_MS      10000
#define WDT_TIMEOUT_S       15
#define ACK_DELAY_MS        50       // gives the TX time to switch to receive
