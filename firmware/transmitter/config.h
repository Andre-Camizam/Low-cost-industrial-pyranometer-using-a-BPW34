#pragma once
// ============================================================
//  TRANSMITTER configuration: everything adjustable lives here.
// ============================================================
#define ID_EQUIPO   "PIR-001"
#define FW_VERSION  "4.1"
#define FECHA_CAL   "2026-12-15"

// ---------- Analog inputs ----------
#define PIN_ADC_G       16          // photodiode (BPW34)
#define PIN_ADC_LM      15          // LM35 (photodiode temperature)
#define PIN_ADC_NTC     12          // NTC (instrument body temperature)
#define DIV_FACTOR_G    1.0f        // (Ra+Rb)/Rb if a divider is used
#define DIV_FACTOR_LM   1.0f
#define DIV_FACTOR_NTC  1.0f
#define N_SAMPLES       16

// ---------- Validity limits (mV) ----------
#define MV_MIN_VALID_G    500
#define MV_MIN_VALID_LM   500
#define MV_MIN_VALID_NTC  700
#define PIN_MV_SAT        3100.0f   // LM35 and NTC
// Without a divider the ADC does not read above ~3.1 V. If a divider is added
// to the photodiode, set its DIV_FACTOR_G and raise this limit (e.g. 4800).
#define G_MV_SAT          3000.0f

// ---------- Scales (mV -> magnitude) ----------
#define V_MIN_MV        680.0f      // 0.68 V = 0 (photodiode and LM35)
#define V_MIN_NTC_MV    900.0f      // 0.90 V = 0 C (NTC)
#define V_MAX_MV        2970.0f
#define G_CAL_W         1200.0f     // W/m2 at 2.97 V
#define G_FULL_SCALE    1200.0f     // W/m2 that correspond to 20 mA
#define T_LM_MAX        85.0f
#define T_NTC_MAX       100.0f

// ---------- Irradiance model ----------
#define K0              ((V_MAX_MV - V_MIN_MV) / 1000.0f / G_CAL_W)   // V per W/m2
#define ALPHA           0.001f      // 0.1 % per degC
#define T0_C            25.0f
#define F0              1.0f

// ---------- Calibration (least squares vs Modbus reference) ----------
// G_cal = CAL_A * G_comp + CAL_B     RMSE = 9.4 W/m2, R2 = 0.993
// Valid for F0 = 1.0 and up to ~900 W/m2. Recalibrate if the model changes.
#define CAL_A           1.0548f
#define CAL_B           (-30.251f)

// ---------- 4-20 mA output (PWM + V/I converter) ----------
#define PIN_PWM         38
#define PWM_FREQ        10000
#define PWM_RES         12
#define PWM_MIN_PCT     1.264f      // duty for 4 mA
#define PWM_MAX_PCT     88.635f     // duty for 20 mA
#define MA_MIN          3.8f        // NAMUR NE43 lower limit
#define MA_MAX          20.5f       // NAMUR NE43 upper limit
#define DUTY_ALARM_PCT  100.0f      // ~22.1 mA = high alarm
#define MA_ALARM        (4.0f + (DUTY_ALARM_PCT - PWM_MIN_PCT) / (PWM_MAX_PCT - PWM_MIN_PCT) * 16.0f)
#define G_OVERRANGE     (G_FULL_SCALE * (MA_MAX - 4.0f) / 16.0f)       // 20.5 mA

// ---------- Plausibility checks ----------
#define G_JUMP_MAX          600.0f  // W/m2 between samples
#define GRAD_T_MAX_C        30.0f   // |LM35 - NTC|
#define BODY_TEMP_ALERT_C   80.0f   // NTC alert (code 3)
#define BODY_TEMP_RESET_C   75.0f   // alert clears below this (hysteresis)

// ---------- Timing and LoRa link ----------
#define PERIOD_MS           1000
#define ACK_TIMEOUT_MS      1500
#define MAX_TRIES           2       // sends per packet when the link is healthy
#define FAILS_LINK          3       // cycles without ACK -> link degraded flag
#define FAILS_REINIT        5       // cycles without ACK -> restart radio
#define RADIO_RETRY_MS      10000
#define WDT_TIMEOUT_S       15
#define RECENT_RESET_CYCLES 30      // cycles that flag an abnormal reset
