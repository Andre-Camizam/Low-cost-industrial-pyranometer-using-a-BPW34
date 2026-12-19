#pragma once
// ============================================================
//  Board pins (LilyGo T3-S3 V1.2, SX1262) and LoRa parameters.
//  SHARED FILE: must be identical in transmitter and receiver.
// ============================================================
#define OLED_SDA   18
#define OLED_SCL   17
#define OLED_ADDR  0x3C

#define LORA_SCK   5
#define LORA_MISO  3
#define LORA_MOSI  6
#define LORA_CS    7
#define LORA_RST   8
#define LORA_DIO1  33
#define LORA_BUSY  34

#define LORA_FREQ_MHZ  915
#define LORA_BW_KHZ    125
#define LORA_SF        9
#define LORA_CR        5
#define LORA_SYNC      0x12
#define LORA_PWR       14
