#pragma once
// LoRa link (receiver side).
#include <Arduino.h>

bool  rxlink_init();
bool  rxlink_ok();
bool  rxlink_available();            // a packet arrived (DIO1 flag)
int   rxlink_read(String &msg);      // RadioLib code; stores RSSI and SNR
float rxlink_rssi();
float rxlink_snr();
bool  rxlink_sendAck(uint32_t n);    // "ACK,<n>"
void  rxlink_listen();               // back to receive mode
// Restarts the radio if it is silent for too long or failed to start.
// Returns true if something changed (the screen should be redrawn).
bool  rxlink_maintain(unsigned long tLastPacket);
