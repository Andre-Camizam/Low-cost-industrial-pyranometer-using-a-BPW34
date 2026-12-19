# Low-cost industrial pyranometer using a BPW34

Open-source low-cost industrial pyranometer based on a BPW34 photodiode with LM35/NTC temperature compensation, 4-20 mA output (NAMUR NE43) and LoRa telemetry (ESP32-S3 + SX1262). Calibrated against a Modbus reference pyranometer.

The instrument measures global solar irradiance in W/m², exposes it as a standard 4-20 mA signal for PLC/SCADA integration, shows it on a local OLED display and streams it over LoRa to a receiver that logs it to a PC (MATLAB). It includes the self-diagnostics expected from an industrial transmitter: sensor open/short detection, saturation and over-range flags, a fail-high alarm level on the current loop, watchdog and link supervision.

> **Status:** working prototype, firmware v4.1. Not an ISO 9060 certified instrument (see [Limitations](#limitations)).

**Quick links:** [Firmware](firmware/README.md) · [Hardware](hardware/) · [Build guide](docs/build_guide.md) · [Calibration](docs/calibration.md) · [Status codes](docs/status_codes.md) · [Validation](docs/validation.md)

---

## Key features

- **Sensor:** BPW34 silicon photodiode (7 mm² active area, ±60° half-angle) read through a transimpedance amplifier.
- **Temperature compensation:** an LM35 on the photodiode corrects the sensitivity drift (0.1 %/°C); an NTC monitors the internal body temperature.
- **Industrial output:** 4-20 mA with NAMUR NE43 levels (3.8-20.5 mA measuring range, ≈22.1 mA fail-high alarm).
- **LoRa telemetry:** 915 MHz, acknowledged frames with retries and CRC-16.
- **Local indication:** 128×64 OLED with irradiance, loop current, temperatures, status codes and alarm banners (transmitter and receiver).
- **Diagnostics:** per-channel status codes, system status bit mask, brown-out/watchdog reboot detection and persistent reboot counter.
- **Data logging:** MATLAB scripts to acquire, calibrate and plot against a reference instrument.

## System overview

```
                      ┌─────────────────────────── TRANSMITTER (T3-S3) ───────────────────────────┐
  BPW34 ── TIA ───────┤ ADC GPIO16                                                                │
  LM35  (on BPW34) ───┤ ADC GPIO15      G_lin → temp. compensation → calibration → G_cal          ├── PWM → V/I converter → 4-20 mA
  NTC   (body) ───────┤ ADC GPIO12      status codes · alarms · watchdog                          │
                      │                 OLED + SX1262 LoRa (915 MHz)                              │
                      └───────────────────────────────┬───────────────────────────────────────────┘
                                                      │ LoRa frame (CRC-16) ⇄ ACK
                                      ┌───────────────┴─────────────── RECEIVER (T3-S3) ──────┐
                                      │ OLED · decoded status · RSSI/SNR                       ├── USB serial → MATLAB → CSV
                                      └────────────────────────────────────────────────────────┘
```

## Measurement model

All voltages are millivolts at the ADC input.

| Quantity | Formula |
|---|---|
| Sensitivity `K0` | (2970 − 680) mV / 1200 W/m² = 1.908 mV per W/m² |
| Linear irradiance `G_lin` | (V_G − 680 mV) / K0 |
| Photodiode temperature `T_LM35` | (V_LM35 − 680 mV) / (2970 − 680 mV) × 85 °C |
| Body temperature `T_NTC` | (V_NTC − 900 mV) / (2970 − 900 mV) × 100 °C |
| Compensated `G_comp` | G_lin / [1 + 0.001 · (T_LM35 − 25 °C)] |
| **Calibrated `G_cal`** | **CAL_A · G_comp + CAL_B** (current: `CAL_A = 1.0548`, `CAL_B = −30.251`) |

The photodiode channel uses a 0.68 V "live zero" (0.68 V = 0 W/m²), so a broken wire or a dead ADC (≈ 0 V) can be told apart from darkness.

## 4-20 mA output

The current is generated from a 10 kHz, 12-bit PWM signal through a V/I converter. The duty cycle is calibrated so that the loop current is exact:

| Loop current | PWM duty | Meaning |
|---|---|---|
| 4 mA | 1.264 % | 0 W/m² |
| 20 mA | 88.635 % | Full scale (default 1200 W/m², set by `G_FONDO_ESCALA`) |
| 20.5 mA | ≈ 91.4 % | Over-range limit (output is clamped here) |
| ≈ 22.1 mA | 100 % | **Fail-high alarm** (photodiode channel failed or saturated) |

At power-up the output starts in alarm and only switches to the measurement once a valid reading is available. Loop failures are always signalled **above** the range, because the minimum PWM duty does not allow a NE43 low alarm (≤ 3.6 mA).

## Diagnostics and status codes

Each LoRa frame carries four status values. Full details are in [`docs/status_codes.md`](docs/status_codes.md); the codes as implemented in the firmware are also listed in [`firmware/README.md`](firmware/README.md).

**Photodiode channel (`Est_G`)**

| Code | Meaning |
|---|---|
| 0 | OK |
| 1 | No signal (< 0.5 V: open/short wire or ADC failure) → **alarm, 22.1 mA** |
| 2 | Saturated (> 3.0 V) → **alarm, 22.1 mA** |
| 3 | Over-range (> 1237.5 W/m², output clamped to 20.5 mA) |
| 4 | Suspicious jump (> 600 W/m² between consecutive samples) |

**LM35 channel (`Est_LM35`):** 0 OK · 1 no signal (< 0.5 V) · 2 out of range (> 3.1 V).
**NTC channel (`Est_NTC`):** 0 OK · 1 no signal (< 0.7 V) · 2 out of range (> 3.1 V) · 3 body over-temperature (≥ 80 °C, clears at ≤ 75 °C).

**System (`Est_SIS`, bit mask)**

| Bit value | Meaning |
|---|---|
| 1 | Uncompensated: LM35 failed, 25 °C is assumed |
| 2 | Thermal gradient: \|T_LM35 − T_NTC\| > 30 °C |
| 4 | Abnormal reboot (watchdog, brown-out or panic) in the last 30 packets |
| 8 | LoRa link without ACK for 3 or more consecutive cycles |
| 16 | 4-20 mA output is in alarm |

Other protections: 15 s watchdog, persistent reboot counter, LoRa retries (re-initialisation of the radio after repeated failures), duplicate and lost-packet detection in the receiver, and "no signal" banner after 10 s without packets. LoRa or display failures never stop the measurement or the 4-20 mA output.

## Hardware

| Block | Implementation |
|---|---|
| MCU + radio + display | LilyGo T3-S3 (ESP32-S3, SX1262, SSD1306 OLED), two units (transmitter, receiver) |
| Photodiode front end | BPW34 + transimpedance amplifier (MCP6002), 0.68 V offset reference; feedback 55 kΩ ∥ 2.2 µF in the current prototype |
| Temperature | LM35 attached to the BPW34, NTC inside the enclosure |
| Current loop | PWM → filter → voltage-to-current converter (4-20 mA) |

Schematic, wiring diagram, bill of materials and photos are in [`hardware/`](hardware/). Component values in the schematic are authoritative.

![Wiring diagram](hardware/wiring_diagram.png)

**Pin map (T3-S3)**

| Function | GPIO |
|---|---|
| Photodiode ADC / LM35 ADC / NTC ADC | 16 / 15 / 12 |
| PWM (4-20 mA) | 38 |
| OLED SDA / SCL | 18 / 17 |
| LoRa SCK / MISO / MOSI / CS | 5 / 3 / 6 / 7 |
| LoRa RST / DIO1 / BUSY | 8 / 33 / 34 |

**LoRa settings (identical in both units):** 915 MHz, BW 125 kHz, SF9, CR 4/5, sync word 0x12, 14 dBm, preamble 8.

## Repository layout

```
pyranometer-bpw34/
├── README.md
├── LICENSE
├── .gitignore
├── firmware/
│   ├── README.md                            # firmware structure, libraries, status codes, serial CSV
│   ├── common/                              # master copy of the files shared by both sketches
│   ├── transmitter/transmitter.ino          # transmitter (measurement, 4-20 mA, LoRa) + modules
│   └── receiver/receiver.ino                # receiver (display, serial/CSV output) + modules
├── matlab/
│   ├── data_logger.m                        # acquires the receiver's serial stream to CSV
│   ├── calibrate_sensor.m                   # computes CAL_A and CAL_B against a reference
│   └── plot_results.m                       # reference vs instrument plots and error
├── data/                                    # calibration and field-test CSV files
├── hardware/                                # schematic, wiring, BOM, photos
└── docs/                                    # build guide, status codes, calibration, validation
```

## Getting started

### 1. Firmware

1. Install the Arduino IDE with the **ESP32 board package** (Espressif).
2. Install the libraries **RadioLib**, **Adafruit GFX Library** and **Adafruit SSD1306**.
3. Select an ESP32-S3 board for the LilyGo T3-S3 and enable **USB CDC On Boot** (otherwise the serial port stays silent).
4. Open `firmware/transmitter/transmitter.ino` and upload it to the transmitter, then `firmware/receiver/receiver.ino` to the receiver. **Both units must run the same firmware version**: the frame format and CRC changed in v4.x. Each sketch is split into several files; see [`firmware/README.md`](firmware/README.md) for the file structure and the rule for the shared files.

### 2. Data acquisition (MATLAB R2019b or later)

1. Connect the receiver by USB and set the COM port in `matlab/data_logger.m`.
2. Run the script. It plots the signals live and writes a CSV file; it never overwrites an existing file.
3. Close the figure to stop the acquisition.

CSV columns: `tiempo` (PC timestamp), `n` (packet counter), `G_cal`, `G_lin`, `G_comp` (W/m²), `T_LM35`, `T_NTC` (°C), `mV_G`, `mV_LM35`, `mV_NTC`, `mA`, `Est_G`, `Est_LM35`, `Est_NTC`, `Est_SIS`, `Reinicios` (reboot counter), `Uptime_s`, `RSSI`, `SNR`.

## Calibration workflow

1. Set `CAL_A = 1.0` and `CAL_B = 0.0` in the transmitter firmware (`firmware/transmitter/`) and upload it, so `G_cal` equals `G_comp`.
2. Record the instrument next to the Modbus reference pyranometer under a wide range of irradiance (shade to full sun) with `data_logger.m`.
3. Run `matlab/calibrate_sensor.m`. It aligns both records in time, keeps only samples with `Est_G = 0`, fits `G_ref = A · G_comp + B` and prints the two `#define` lines ready to paste.
4. Paste `CAL_A` and `CAL_B` into the transmitter firmware and upload it again.
5. Validate on a different session with `matlab/plot_results.m`.

Repeat the calibration after changing any analog hardware or any of `V_MIN_MV`, `G_CAL_W` or `ALPHA`. More details in [`docs/calibration.md`](docs/calibration.md).

## Results

Against the Modbus reference pyranometer, the least-squares calibration gives **RMSE = 9.4 W/m²** and **R² = 0.993**, valid up to about 900 W/m² (the range covered by the calibration data). See [`docs/validation.md`](docs/validation.md) for the data and plots.

## Limitations

- A silicon photodiode (BPW34, 400-1100 nm) does not have the flat broadband response of a thermopile pyranometer, so the result depends on the spectrum of the light. The empirical calibration is valid for the conditions in which it was made (natural sunlight).
- The cosine response of the BPW34 plus its diffuser has not been characterised; errors increase at low sun elevation.
- The calibration covers up to about 900 W/m². Above that range the reading is an extrapolation.
- The instrument is not certified to ISO 9060 or calibrated by an accredited laboratory.
- The analog input range of the photodiode channel is 0.5-3.0 V (the ESP32-S3 ADC flattens near 3.1 V). A voltage divider and a firmware change are needed to extend it.

## Background

The front-end design (photodiode selection, transimpedance amplifier and 4-20 mA scaling) started as a coursework project in Industrial Instrumentation at Universidad Nacional de Piura, which compared LDR and photodiode sensors and selected the BPW34 for its wider acceptance angle and larger active area.

## Documentation

| Document | Content |
|---|---|
| [`firmware/README.md`](firmware/README.md) | Firmware file structure, libraries, status codes, serial CSV format |
| [`docs/build_guide.md`](docs/build_guide.md) | How to build and assemble the instrument |
| [`docs/status_codes.md`](docs/status_codes.md) | Detailed meaning of every status code and alarm |
| [`docs/calibration.md`](docs/calibration.md) | Calibration procedure and fitting method |
| [`docs/validation.md`](docs/validation.md) | Validation data against the reference pyranometer |
| [`hardware/`](hardware/) | Schematic, wiring diagram, bill of materials and photos |

## License

Released under the MIT License. See [`LICENSE`](LICENSE).

## Author

[Andre-Camizam](https://github.com/Andre-Camizam)
