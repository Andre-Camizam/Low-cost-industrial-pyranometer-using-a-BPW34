# Build guide

[← Project overview](../README.md) · [Firmware](../firmware/README.md) · [Calibration](calibration.md) · [Status codes](status_codes.md) · [Hardware](../hardware/)

This guide explains how to assemble, program and check the instrument: one transmitter (sensor, 4-20 mA output, LoRa) and one receiver (display and PC logging).

> **The schematic in [`hardware/`](../hardware/) is authoritative for component values.** This guide gives the electrical requirements the firmware expects and the order of work. Items marked **TODO** depend on your final schematic and bill of materials.

---

## 1. Parts overview

| Block | Implementation |
|---|---|
| Microcontroller, radio and display | LilyGo T3-S3 (ESP32-S3, SX1262, SSD1306 OLED). Two units: transmitter and receiver |
| Photodiode | BPW34 (7 mm² active area, ±60° half-angle) behind a diffuser |
| Front end | Transimpedance amplifier (MCP6002) with a 0.68 V offset reference. Current prototype: feedback 55 kΩ in parallel with 2.2 µF |
| Photodiode temperature | LM35 attached to the BPW34 |
| Body temperature | NTC inside the enclosure |
| Current loop | PWM → filter → voltage-to-current converter (4-20 mA) |
| Antenna | 915 MHz antenna on both units |
| Enclosure | 3D-printed box, **TODO** (model files and print settings) |
| Tools | Multimeter, calibrated ammeter for the loop, soldering iron, USB cable |

The full list with quantities and suppliers goes in [`hardware/bill_of_materials.csv`](../hardware/) (**TODO**).

## 2. Electrical requirements the firmware expects

The firmware reads three analog voltages and does the rest in software. All voltages are at the ADC input of the T3-S3 and must stay below about 3.1 V (the ESP32-S3 ADC flattens near that value).

| Channel | Pin | Scale expected by the firmware |
|---|---|---|
| Photodiode (TIA output) | GPIO 16 | 0.68 V in darkness (0 W/m²), 2.97 V at 1200 W/m² |
| LM35 (conditioned) | GPIO 15 | 0.68 V = 0 °C, 2.97 V = 85 °C |
| NTC (conditioned) | GPIO 12 | 0.90 V = 0 °C, 2.97 V = 100 °C |

Why the 0.68 V "live zero": a healthy sensor in darkness reads 680 mV, while a broken wire or a dead ADC reads close to 0 V. The firmware can therefore tell darkness from a fault (see [Status codes](status_codes.md)).

With these scales the sensitivity is 1.908 mV per W/m². If your TIA gain is different, change `V_MIN_MV`, `V_MAX_MV` and `G_CAL_W` in `firmware/transmitter/config.h` and calibrate again.

## 3. Pin map (T3-S3)

| Function | GPIO |
|---|---|
| Photodiode ADC / LM35 ADC / NTC ADC | 16 / 15 / 12 |
| PWM for the 4-20 mA converter | 38 |
| OLED SDA / SCL | 18 / 17 |
| LoRa SCK / MISO / MOSI / CS | 5 / 3 / 6 / 7 |
| LoRa RST / DIO1 / BUSY | 8 / 33 / 34 |

The OLED and the LoRa radio are on the board; only the analog inputs and the PWM output need external wiring.

## 4. Assembly order

Build and test in stages. It is much easier to find a fault when each block has been checked on its own.

### Stage 1: photodiode and TIA

1. Build the TIA and the 0.68 V reference as in the schematic. Power it as the schematic indicates.
2. Cover the photodiode. The TIA output should read about 0.68 V.
3. Expose it to light. The voltage should rise smoothly. In full sun it should approach, but not exceed, about 3 V.
4. Only then connect the output to GPIO 16.

Keep the wire between the photodiode and the amplifier input short and shielded. The signal is a current of a few microamperes and picks up interference easily.

### Stage 2: temperature channels

1. Attach the LM35 to the BPW34 so that it follows the photodiode temperature.
2. Place the NTC inside the enclosure, away from the direct sun.
3. Check the conditioned outputs at room temperature against the scales in section 2.

### Stage 3: current loop

1. Build the PWM filter and the V/I converter as in the schematic. Use the loop supply and load specified there (**TODO**: supply voltage and maximum loop resistance).
2. Put the calibrated ammeter in series with the loop.
3. Upload the transmitter firmware (section 5). At power-up the output starts in alarm, so the ammeter should show about 22.1 mA until the first valid reading.
4. Adjust the PWM end points so that the loop is exact. The firmware uses a duty of 1.264 % for 4 mA and 88.635 % for 20 mA (`PWM_MIN_PCT` and `PWM_MAX_PCT`). Compare the ammeter with the `mA` value printed on the serial port; if they differ, correct those two constants.
5. Check intermediate points, for example 8, 12 and 16 mA, to confirm that the converter is linear.

### Stage 4: enclosure

1. Fit the photodiode and the diffuser on the top, facing the sky and level.
2. Make the enclosure watertight where the cables go through and keep the LM35 close to the photodiode.
3. Avoid mounting the instrument next to hot surfaces. The NTC code 3 alert triggers at 80 °C.

## 5. Firmware

1. Install the Arduino IDE with the **ESP32 board package** (Espressif).
2. Install the libraries **RadioLib**, **Adafruit GFX Library** and **Adafruit SSD1306**.
3. Select an ESP32-S3 board for the LilyGo T3-S3 and enable **USB CDC On Boot**. Without it the serial port stays silent.
4. Open `firmware/transmitter/transmitter.ino` and upload it to the transmitter.
5. Open `firmware/receiver/receiver.ino` and upload it to the receiver.

**Both units must run the same firmware version.** The frame format and the CRC changed in v4.x. If you edit a shared file (`frame`, `status_codes`, `board_config`), edit it in `firmware/common/` and copy it to both sketch folders. See [`firmware/README.md`](../firmware/README.md).

Settings you may want to change in `firmware/transmitter/config.h`:

| Setting | Meaning |
|---|---|
| `ID_EQUIPO` | Name of the unit, shown at start-up |
| `G_FULL_SCALE` | Irradiance that corresponds to 20 mA (default 1200 W/m²) |
| `CAL_A`, `CAL_B`, `FECHA_CAL` | Calibration, see [Calibration](calibration.md) |
| `PERIOD_MS` | Measurement period (default 1000 ms) |

LoRa settings are identical in both units: 915 MHz, bandwidth 125 kHz, spreading factor 9, coding rate 4/5, sync word 0x12, 14 dBm, preamble 8. Make sure the frequency is allowed in your country and use the correct antenna.

## 6. First power-up checks

Open the serial monitor of the transmitter at 115200 baud. At start-up it prints the unit name, the firmware version, the calibration and a power-on self test line with the voltage and code of each channel.

| Test | Expected result |
|---|---|
| Sensor covered | `mV_G` ≈ 680, `G_cal` ≈ 0, `mA` ≈ 4, all codes 0 |
| Sensor in daylight | `G_cal` follows the light, `mA` rises, `Est_G` = 0 |
| Disconnect the photodiode wire | `Est_G` = 1, `mA` ≈ 22.1, `Est_SIS` has bit 16 |
| Disconnect the LM35 | `Est_LM35` = 1, `Est_SIS` has bit 1, irradiance still reported |
| Switch the receiver off | `Est_SIS` has bit 8 after about 3 cycles. The measurement and the 4-20 mA output continue |
| Switch the receiver on again | Link recovers, bit 8 clears |
| Warm the NTC above 80 °C | `Est_NTC` = 3, clears below 75 °C, output not affected |

Reconnect each wire after the test. This list is the quickest way to confirm that every diagnostic works before putting the instrument outdoors.

## 7. Receiver and PC logging

1. Connect the receiver to the PC by USB.
2. Set the COM port in `matlab/data_logger.m`.
3. Run the script (MATLAB R2019b or later). It plots the signals live and writes a CSV file. It never overwrites an existing file.
4. Close the figure to stop.

The CSV columns are listed in [`firmware/README.md`](../firmware/README.md#serial-csv-receiver-read-by-matlab).

## 8. Troubleshooting

| Problem | Likely cause and fix |
|---|---|
| Serial monitor is blank | **USB CDC On Boot** is disabled. Enable it and upload again |
| Receiver shows "no signal" | Different firmware versions, different LoRa settings, antenna missing, too far apart |
| Reading stuck at 0 W/m² in daylight | Photodiode polarity, TIA output not reaching GPIO 16, diffuser covering the sensor |
| `Est_G` = 1 all the time | Open wire or no supply in the TIA. Measure GPIO 16 with the multimeter |
| `Est_G` = 2 in sunlight | Signal above 3.0 V. The TIA gain is too high for the full-sun photocurrent |
| Reading noisy | Long unshielded wire at the photodiode, no filter capacitor, supply ripple |
| 4-20 mA does not match `mA` | PWM end points not adjusted (stage 3), loop supply too low for the load |
| Frequent abnormal reboots (`Est_SIS` bit 4) | Unstable supply (brown-out). Check the power source and the wiring |

## 9. Design history

The front end started as a coursework project in Industrial Instrumentation at the Universidad Nacional de Piura (January 2026). That version measured illuminance in lux and derived PPFD and DLI for mint cultivation. It compared an LDR and several photodiodes, chose the BPW34 for its wider acceptance angle and larger area, used an LMC662 as the transimpedance amplifier, an OP07 with an NPN transistor as the 4-20 mA transmitter, and an ESP32 with an ADS1115 for the digital part.

This repository continues that work with a different goal: a low-cost pyranometer for global solar irradiance in W/m², calibrated against a Modbus reference, with a PWM-based current loop, temperature compensation, diagnostics and LoRa telemetry. The measurement model, the electronics and the firmware are therefore different from the coursework version.
