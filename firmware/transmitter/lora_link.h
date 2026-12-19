#pragma once
// LoRa link (transmitter side): init, send with ACK, retries, radio restart.
#include <Arduino.h>

bool     lora_init();
bool     lora_ok();
bool     lora_linkDegraded();     // FAILS_LINK cycles in a row without ACK, or radio down
uint32_t lora_ackCount();

// Sends msg and waits for "ACK,<seq>". Handles retries, failure counting,
// radio restart and re-initialisation. Returns true if the ACK arrived.
bool     lora_sendWithAck(const char *msg, uint32_t seq);
