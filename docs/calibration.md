# Calibration

[← Project overview](../README.md) · [Firmware](../firmware/README.md) · [Validation](validation.md) · [Status codes](status_codes.md)

The instrument is calibrated against a Modbus reference pyranometer by a least-squares line fit. This page explains the measurement model, the procedure, and where the current `CAL_A` and `CAL_B` come from.

> **Status:** the values currently in the firmware come from the 2026-12-15 session (see [section 5](#5-current-calibration)). A new calibration with firmware v4.1 and a wider irradiance range is planned, and this page will be updated with its results.

---

## 1. What is being calibrated

All voltages are millivolts at the ADC input.

| Step | Quantity | Formula |
|---|---|---|
| 1 | Photodiode sensitivity `K0` | (2970 − 680) mV / 1200 W/m² = 1.908 mV per W/m² |
| 2 | Linear irradiance `G_lin` | (V_G − 680 mV) / K0 |
| 3 | Photodiode temperature `T_LM35` | (V_LM35 − 680 mV) / (2970 − 680 mV) × 85 °C |
| 4 | Compensated irradiance `G_comp` | `G_lin` / [1 + 0.001 · (`T_LM35` − 25 °C)] |
| 5 | **Calibrated irradiance `G_cal`** | **`CAL_A` · `G_comp` + `CAL_B`** |

Steps 1 to 4 are fixed by the analog hardware and by `V_MIN_MV`, `V_MAX_MV`, `G_CAL_W` and `ALPHA` in `firmware/transmitter/config.h`. Step 5 is the empirical correction obtained here:

- `CAL_A` (gain) absorbs the difference between the nominal sensitivity and the real one, including the diffuser, the spectral response and the optics.
- `CAL_B` (offset, W/m²) absorbs any residual zero error.

The calibration is valid for the conditions in which it was recorded, mainly natural sunlight. A silicon photodiode does not have the flat broadband response of a thermopile, so the result depends on the light spectrum (see the limitations in the main README).

## 2. When to calibrate again

Repeat the calibration after changing any of:

- Analog hardware: photodiode, TIA feedback resistor or capacitor, op-amp, offset reference, diffuser.
- Any of `V_MIN_MV`, `V_MAX_MV`, `G_CAL_W`, `ALPHA` or `F0`.
- The LM35 or its position on the photodiode.

## 3. What you need

- The instrument (transmitter and receiver) running the same firmware version.
- A Modbus reference pyranometer mounted next to the instrument, in the same plane and with the same orientation, and its logger that writes a CSV with a `timestamp` column and the irradiance in register `Addr 5`.
- A PC with MATLAB R2019b or later, with the receiver connected by USB.
- Both PC and reference logger clocks set correctly. A clock offset between them is corrected with `desfase_s` in the script.
- A day with a **wide range of irradiance**: from shade or early morning up to full sun at midday. The fit is only trustworthy inside the range it was recorded.

## 4. Procedure

### Step 1: record raw data

1. In `firmware/transmitter/config.h` set:
   ```c
   #define CAL_A   1.0f
   #define CAL_B   (0.0f)
   ```
   Upload the transmitter again. Now `G_cal` equals `G_comp`.
2. Place the instrument and the reference side by side. Keep the diffuser clean and both sensors level.
3. Set the COM port and the file name in `matlab/data_logger.m` and run it. It writes one row per second and never overwrites an existing file.
4. Record for several hours so that the data covers the full range. Start the reference logger at the same time.
5. Stop the logger by closing its figure. Save both files in `data/`, using these names:
   - `calibration_reference_modbus.csv` for the reference.
   - `calibration_prototype.csv` for the instrument.

Before recording, it is worth checking the zero: cover the sensor completely and read `G_comp`. It should be close to 0 W/m² and `mV_G` close to 680 mV. A large reading in darkness is a hardware offset and is better fixed in the circuit than with `CAL_B`.

### Step 2: compute `CAL_A` and `CAL_B`

1. Open `matlab/calibrate_sensor.m` and edit the two file names (`archivoRef` and `archivoSen`) to point to your CSV files. Set `desfase_s` if the reference clock is ahead or behind the PC clock.
2. Run the script. It does the following:
   - Interpolates the reference at the timestamps of the instrument.
   - Keeps only samples with `Est_G = 0` (no fault, no saturation, no over-range, no jump).
   - Fits `G_ref = A · G_comp + B` with a first-degree least-squares fit.
   - Prints RMSE, R², the number of points and the range of data used.
   - Prints two ready-to-paste `#define` lines and plots the scatter with the fitted line and the time series.
3. Check the plots. The points should follow a line with no clear curvature and no separate clouds (which would indicate a time misalignment).

### Step 3: load the result into the firmware

1. Paste the two lines into `firmware/transmitter/config.h`:
   ```c
   #define CAL_A   1.0548f
   #define CAL_B   (-30.251f)
   ```
   (The numbers above are the current values; use the ones the script prints.)
2. Update `FECHA_CAL` with the date of the calibration session and the comment lines above `CAL_A`.
3. Upload the transmitter. The serial banner prints `G_cal = A * G_comp + (B)` at start-up, so you can confirm the values were loaded.

### Step 4: validate on another session

Never judge a calibration with the same data used to fit it. Record a different day and follow [Validation](validation.md).

## 5. Current calibration

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| `CAL_A` | 1.0548 |
| `CAL_B` | −30.251 W/m² |
| RMSE | 9.4 W/m² |
| R² | 0.993 |
| Session | about 3 h 07 min (12:32 to 15:39), about 11,200 matched samples |
| Irradiance covered | about 74 to 877 W/m² on the instrument side; most of the samples are below 250 W/m² (median 165 W/m²) |
| Reference | Modbus pyranometer, register `Addr 5` |
| Firmware at that time | Earlier format (the raw CSV has the old column layout); the calibration is to be repeated with v4.1 |

How to read these numbers:

- Before the fit, the RMSE of the uncalibrated reading against the reference was about 22.7 W/m². After the fit it is 9.4 W/m². These are in-sample figures, calculated on the same data used to fit.
- The data are concentrated at low irradiance, so the line is better constrained there than near 1000 W/m². Above about 900 W/m² the reading is an extrapolation.
- The negative `CAL_B` means the instrument read higher than the reference at low irradiance in that session. That may be real or may come from a zero offset or a small time misalignment, which is why the zero check in step 1 is recommended.

## 6. Notes on the method

- **Fit direction.** The reference is the independent quantity that defines "truth", so the fit is `G_ref = A · G_comp + B`. The result is applied directly in the firmware.
- **Time alignment.** The two instruments log at different rates and with different clocks. The script interpolates the reference to the instrument timestamps. If a fast cloud edge shows up shifted between the two curves, adjust `desfase_s`.
- **Filtering.** Samples flagged by the diagnostics are excluded so that faults do not bias the line. See [Status codes](status_codes.md).
- **Why a straight line.** The photodiode and the TIA are linear, and the temperature effect is already compensated before the fit. If the residuals show a clear curve in a new session, investigate the hardware (TIA saturation, diffuser) before adding terms.
- **Temperature.** The compensation uses `ALPHA = 0.001` per °C (0.1 %/°C). Calibrating on a very hot or very cold day relative to normal use may bias the fit. Note the temperatures of the session in the validation report.
