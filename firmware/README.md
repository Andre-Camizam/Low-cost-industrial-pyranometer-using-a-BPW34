# Firmware

[← Project overview](../README.md) · [Getting started](../README.md#getting-started) · [Calibration workflow](../README.md#calibration-workflow) · [Status codes (docs)](../docs/status_codes.md) · [Hardware](../hardware/)

Two Arduino sketches (ESP32-S3, LilyGo T3-S3 with SX1262). Open each folder as its own sketch.

```
transmitter/                  receiver/
  transmitter.ino  (main)       receiver.ino  (main)
  config.h                      config.h
  device.h/.cpp                 device.h/.cpp
  sensors.h/.cpp                lora_link.h/.cpp
  irradiance.h/.cpp             serial_output.h/.cpp
  diagnostics.h/.cpp            display_ui.h/.cpp
  output_4_20ma.h/.cpp
  lora_link.h/.cpp
  display_ui.h/.cpp
  -- shared, identical in both folders (master copy in common/) --
  board_config.h  frame.h/.cpp  status_codes.h/.cpp
```

If you edit a shared file (`frame`, `status_codes`, `board_config`), edit it in `common/` and copy it to both sketch folders. TX and RX must always use the same version.

## Libraries
RadioLib, Adafruit GFX, Adafruit SSD1306 (ESP32 Arduino core 2.x or 3.x).

## Status codes (0 = OK)
| Channel | Code | Meaning | 4-20 mA |
|---|---|---|---|
| Photodiode | 1 | No signal (< 500 mV) | alarm ~22.1 mA |
| | 2 | Saturated (> 3000 mV) | alarm ~22.1 mA |
| | 3 | Over-range (> 1237.5 W/m2) | limited to 20.5 mA |
| | 4 | Suspicious jump (> 600 W/m2 between samples) | normal |
| LM35 | 1 / 2 | No signal / saturated | normal (not compensated) |
| NTC | 1 / 2 | No signal / saturated | normal |
| NTC | 3 | Body >= 80 C (clears at 75 C) | normal (alert only) |

| System bit | Value | Meaning |
|---|---|---|
| 0 | 1 | LM35 failed: irradiance not compensated (25 C fixed) |
| 1 | 2 | LM35 - NTC difference > 30 C |
| 2 | 4 | Recent abnormal reset |
| 3 | 8 | LoRa link degraded (TX without ACK) |
| 4 | 16 | 4-20 mA output in alarm |

## Serial CSV (receiver, read by MATLAB)
`n,G_cal,G_lin,G_comp,T_LM35,T_NTC,mV_G,mV_LM35,mV_NTC,mA,Est_G,Est_LM35,Est_NTC,Est_SIS,Reinicios,Uptime_s,RSSI,SNR`

## See also

- [Project overview and features](../README.md)
- [How to upload the firmware and acquire data](../README.md#getting-started)
- [Calibration procedure](../docs/calibration.md) (how `CAL_A` and `CAL_B` are obtained)
- [Detailed status codes](../docs/status_codes.md)
- [Wiring and pin map](../hardware/)
