# Validation

[← Project overview](../README.md) · [Calibration](calibration.md) · [Status codes](status_codes.md)

Validation checks how well the calibrated instrument agrees with the Modbus reference pyranometer **on data that was not used to fit the calibration**.

> **Status: pending.** The independent validation session with firmware v4.1 has not been recorded yet. Until it is, the only figures available are the in-sample fit statistics of the calibration (section 1). The tables in section 4 are left empty on purpose and will be filled with the new data.

---

## 1. What exists today

The calibration of 2026-12-15 gave RMSE = 9.4 W/m² and R² = 0.993. These numbers describe how well the line fits **the same data used to compute it**. They are not an independent validation, and they cover mostly low irradiance (median 165 W/m², maximum about 877 W/m² on the instrument side). Details are in [Calibration, section 5](calibration.md#5-current-calibration).

## 2. Validation procedure

1. Use the calibrated firmware (`CAL_A` and `CAL_B` loaded). Check that the serial banner shows the expected values.
2. Choose a **different day** from the calibration session, preferably with a mix of clear and cloudy periods and a high midday irradiance.
3. Mount the instrument beside the reference, same plane and orientation as in the calibration.
4. Record both with `matlab/data_logger.m` and the reference logger. Save the files in `data/` as:
   - `field_test_reference_modbus_YYYY-MM-DD.csv`
   - `field_test_prototype_YYYY-MM-DD.csv`
5. Run `matlab/plot_results.m` to compare the two records and compute the error.
6. Fill the tables below and attach the plots.

## 3. Metrics

Computed on samples with `Est_G = 0`, after interpolating the reference to the instrument timestamps. Let `e = G_cal − G_ref`.

| Metric | Definition | Why it matters |
|---|---|---|
| Mean bias (MBE) | mean of `e` | Systematic offset, shows if the gain or zero drifted |
| RMSE | square root of mean of `e²` | Overall error in W/m² |
| Maximum absolute error | max of \|`e`\| | Worst case in the session |
| R² | coefficient of determination of `G_ref` vs `G_cal` | Linearity and agreement |
| Relative error by band | mean \|`e`\| / mean `G_ref` inside each irradiance band | Error depends on the level of irradiance |

Also report the number of samples, the fraction rejected by the diagnostics, the ambient temperature range and the sky conditions.

## 4. Results

### 4.1 Session information

| Item | Value |
|---|---|
| Date | _pending_ |
| Place and orientation | _pending_ |
| Firmware version | 4.1 |
| `CAL_A` / `CAL_B` used | _pending_ |
| Reference instrument | _pending (model and serial number)_ |
| Duration and samples | _pending_ |
| Irradiance range covered | _pending_ |
| Temperature range (`T_LM35`) | _pending_ |
| Sky conditions | _pending_ |

### 4.2 Overall error

| Metric | Value |
|---|---|
| MBE (W/m²) | _pending_ |
| RMSE (W/m²) | _pending_ |
| Maximum absolute error (W/m²) | _pending_ |
| R² | _pending_ |
| Samples rejected by diagnostics (%) | _pending_ |

### 4.3 Error by irradiance band

| Band of `G_ref` (W/m²) | Samples | MBE (W/m²) | RMSE (W/m²) | Relative error (%) |
|---|---|---|---|---|
| 0 – 200 | _pending_ | _pending_ | _pending_ | _pending_ |
| 200 – 400 | _pending_ | _pending_ | _pending_ | _pending_ |
| 400 – 600 | _pending_ | _pending_ | _pending_ | _pending_ |
| 600 – 800 | _pending_ | _pending_ | _pending_ | _pending_ |
| 800 – 1000 | _pending_ | _pending_ | _pending_ | _pending_ |
| above 1000 | _pending_ | _pending_ | _pending_ | _pending_ |

### 4.4 Plots

_To be added in `docs/img/`: time series of reference and instrument, scatter with the 1:1 line, and error against irradiance and against time of day._

## 5. 4-20 mA output check

The current loop should be checked separately from the irradiance, with a calibrated ammeter in series with the loop. Record the measured current at several points and compare it with the value expected from `mA` in the CSV.

| `G_cal` (W/m²) | Expected current (mA) | Measured current (mA) | Difference (mA) |
|---|---|---|---|
| 0 | 4.00 | _pending_ | _pending_ |
| 300 | 8.00 | _pending_ | _pending_ |
| 600 | 12.00 | _pending_ | _pending_ |
| 900 | 16.00 | _pending_ | _pending_ |
| 1200 | 20.00 | _pending_ | _pending_ |
| Alarm (photodiode wire open) | ≈ 22.1 | _pending_ | _pending_ |

The expected current is `4 + 16 · G_cal / G_FULL_SCALE` with the default full scale of 1200 W/m².

## 6. Known limitations of this validation

- The reference is the only comparison. The accuracy figures are valid against that instrument and under the conditions of the session.
- The cosine response of the BPW34 with its diffuser has not been characterised, so errors are expected to grow at low sun elevation. Report the time of day with the error.
- The instrument is not certified to ISO 9060 and has not been calibrated by an accredited laboratory.
