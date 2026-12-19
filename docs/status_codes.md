# Status codes and alarms

[← Project overview](../README.md) · [Firmware](../firmware/README.md) · [Build guide](build_guide.md) · [Calibration](calibration.md)

Every measurement cycle (1 s) produces four status values. They travel in each LoRa frame, appear on the OLED of both units, are printed on the serial port and are stored in the CSV columns `Est_G`, `Est_LM35`, `Est_NTC` and `Est_SIS`.

**`0` always means OK.** The thresholds below are the ones implemented in `firmware/transmitter/config.h` and `diagnostics.cpp` (firmware v4.1).

---

## 1. Photodiode channel (`Est_G`)

| Code | Name | Condition | 4-20 mA output | Typical causes |
|---|---|---|---|---|
| 0 | OK | Valid reading | Normal | |
| 1 | No signal | ADC voltage < 500 mV (`MV_MIN_VALID_G`) | **Alarm, ≈ 22.1 mA** | Open or shorted wire, TIA without supply, dead ADC pin |
| 2 | Saturated | ADC voltage > 3000 mV (`G_MV_SAT`) | **Alarm, ≈ 22.1 mA** | TIA output at the top of its range, short to supply, wrong divider factor |
| 3 | Over-range | `G_cal` > 1237.5 W/m² (`G_OVERRANGE`) | Clamped at 20.5 mA | Irradiance above the measuring range |
| 4 | Suspicious jump | `G_cal` changed by more than 600 W/m² between two consecutive samples (`G_JUMP_MAX`) | Normal | Fast shading, loose connection, electrical interference |

How the codes are decided:

- Codes 1 and 2 are decided first, from the voltage at the ADC input.
- Codes 3 and 4 are evaluated only when the channel has no fault (code 0). If both apply, 3 wins over 4.
- The jump check needs a previous valid sample, so it is skipped on the first sample and after a code 1 or 2.
- Only codes 1 and 2 drive the current loop to alarm. Codes 3 and 4 never do.

> **About the over-range window.** The photodiode channel saturates (code 2) at 3000 mV, which is about 1216 W/m² before calibration. With the current `CAL_A` and `CAL_B`, `G_cal` crosses 1237.5 W/m² at about 1202 W/m² of `G_comp`, so code 3 can only appear in a very narrow band before code 2 takes over. If you need a wider over-range margin, add a voltage divider and raise `G_MV_SAT` (see the limitations in the main README).

## 2. LM35 channel (`Est_LM35`)

The LM35 measures the photodiode temperature and is used for the temperature compensation.

| Code | Name | Condition | Effect |
|---|---|---|---|
| 0 | OK | | Compensation active |
| 1 | No signal | ADC voltage < 500 mV (`MV_MIN_VALID_LM`) | Compensation disabled, 25 °C assumed |
| 2 | Out of range | ADC voltage > 3100 mV (`PIN_MV_SAT`) | Compensation disabled, 25 °C assumed |

A failed LM35 does not change the 4-20 mA output; it only sets system bit `1` (see below) so the reading is flagged as uncompensated.

## 3. NTC channel (`Est_NTC`)

The NTC measures the temperature inside the enclosure. It is diagnostic only: it is not used in the irradiance calculation.

| Code | Name | Condition | Effect |
|---|---|---|---|
| 0 | OK | | |
| 1 | No signal | ADC voltage < 700 mV (`MV_MIN_VALID_NTC`) | None on the output |
| 2 | Out of range | ADC voltage > 3100 mV (`PIN_MV_SAT`) | None on the output |
| 3 | Body over-temperature | `T_NTC` ≥ 80 °C (`BODY_TEMP_ALERT_C`) | Alert only. Clears when `T_NTC` ≤ 75 °C (`BODY_TEMP_RESET_C`), so it does not flicker |

Code 3 is evaluated only when the NTC reading is valid.

## 4. System status (`Est_SIS`, bit mask)

`Est_SIS` is a sum of the bit values below. `0` means no system flag. Several flags can be active at the same time.

| Bit | Value | Name | Set when |
|---|---|---|---|
| 0 | 1 | Uncompensated | LM35 failed (`Est_LM35` ≠ 0): irradiance is computed at the fixed 25 °C |
| 1 | 2 | Thermal gradient | \|`T_LM35` − `T_NTC`\| > 30 °C (`GRAD_T_MAX_C`). Checked only when both temperature channels are valid |
| 2 | 4 | Abnormal reboot | The last reset was a watchdog, panic or brown-out, and fewer than 30 packets (`RECENT_RESET_CYCLES`) have been sent since |
| 3 | 8 | LoRa link degraded | 3 or more consecutive cycles without ACK (`FAILS_LINK`), or the radio failed to start |
| 4 | 16 | 4-20 mA in alarm | The photodiode channel is in code 1 or 2 |

**Reading a value:** subtract the largest bit that fits and repeat. For example, `Est_SIS = 17` is `16 + 1`: the current loop is in alarm and the LM35 has failed. `Est_SIS = 12` is `8 + 4`: the radio link is degraded and the unit rebooted abnormally a short time ago.

## 5. The 4-20 mA output at a glance

| Situation | Loop current |
|---|---|
| Power-up, before the first valid reading | ≈ 22.1 mA (alarm) |
| 0 W/m² | 4 mA |
| Full scale (`G_FULL_SCALE`, 1200 W/m² by default) | 20 mA |
| Over-range | Clamped at 20.5 mA |
| Photodiode code 1 or 2 | ≈ 22.1 mA (fail-high alarm) |

Measurements are clamped to the NAMUR NE43 measuring range (3.8 to 20.5 mA). Faults are always signalled **above** the range, because the minimum PWM duty of the converter does not allow a low alarm (≤ 3.6 mA).

**PLC/SCADA setting:** treat any current ≥ 21 mA as a transmitter fault. A reading ≤ 3.6 mA, or 0 mA, means a broken loop wire or a dead transmitter, not a measurement.

## 6. Receiver and link behaviour

- If no packet arrives for 10 s, the receiver shows a "no signal" banner (`NO_SIGNAL_MS`).
- If no packet arrives for 60 s, the receiver restarts its radio (`RX_REINIT_MS`).
- The receiver detects duplicated and lost packets from the packet counter `n`.
- LoRa or display failures never stop the measurement or the 4-20 mA output.
- After repeated missing ACKs the transmitter restarts its radio (`FAILS_REINIT`).

## 7. Quick diagnosis

| You see | Check first |
|---|---|
| `Est_G = 1` | Photodiode wiring, TIA supply, the 0.68 V reference. A dark but healthy sensor reads about 680 mV, not 0 |
| `Est_G = 2` | Photodiode channel above 3.0 V: TIA gain, divider factor, short to supply |
| `Est_G = 4` in clear sky | Loose connection or interference. Real jumps come from cloud edges |
| `Est_SIS & 1` | LM35 wiring and supply |
| `Est_SIS & 4` | Power supply stability (brown-out) or a firmware crash. See `Reinicios` in the CSV |
| `Est_SIS & 8` | Both units on the same firmware version, same LoRa settings, antennas connected, distance |
| `Est_NTC = 3` | The enclosure is at 80 °C or more: direct sun on a closed box, or a heat source inside |
