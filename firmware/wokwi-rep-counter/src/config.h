#pragma once
//
// config.h — pin map, tunable knobs, and Arturo's starter exercise list.
//
// WHY a separate header?
//   Beginners (and future-you) can tweak thresholds and pins in ONE place
//   without hunting through the rest of the sketch.
//
// Real M5StickS3 later:
//   - Replace these GPIO numbers with the Stick's built-in button / I2C / SPI pins
//   - Swap MPU6050 for BMI270 (same imu_sensor.* wrapper API)
//   - Swap ILI9341 for the Stick's 135x240 ST7789 (same screen.* wrapper API)

// ---------------------------------------------------------------------------
// Pins for the Wokwi simulation (see diagram.json)
// ---------------------------------------------------------------------------

// I2C bus shared by the MPU6050 stand-in for the Stick's BMI270.
static const int PIN_I2C_SDA = 8;
static const int PIN_I2C_SCL = 9;

// SPI pins for the ILI9341 TFT (stand-in for the Stick's ST7789).
// Used with hardware SPI: SPI.begin(SCK, -1, MOSI, CS).
static const int PIN_TFT_CS   = 10;
static const int PIN_TFT_DC   = 14;
static const int PIN_TFT_MOSI = 11;
static const int PIN_TFT_SCK  = 12;
// RST is not simulated by wokwi-ili9341; pass -1 to the Adafruit driver.
static const int PIN_TFT_RST  = -1;

// Two push buttons standing in for the Stick's Button A / Button B.
// Wired active-LOW with the ESP32's internal pull-up (pressed = LOW).
static const int PIN_BTN_A = 5;  // primary: confirm / end set / next set
static const int PIN_BTN_B = 6;  // secondary: cycle exercise / end workout

// ---------------------------------------------------------------------------
// Rep-detection knobs (tuned for Wokwi MPU6050 sliders, which are in g)
// ---------------------------------------------------------------------------
//
// Algorithm (see rep_detector.cpp):
//   1. Read acceleration (m/s^2), compute magnitude = sqrt(x^2+y^2+z^2)
//   2. Smooth with a simple exponential moving average (EMA)
//   3. Look at how far the smoothed magnitude is from 1g (~9.81)
//   4. Count a rep when that "dynamic" value crosses above PEAK while we
//      were waiting, then wait until it falls below VALLEY before arming again
//   5. Ignore peaks closer than MIN_REP_MS (debounce / "don't double-count")
//
// Wokwi slider cheat-sheet (Z axis, leave X=0 Y=0):
//   Z = 1.0 g  -> dyn ~= 0     (at rest)
//   Z = 1.5 g  -> dyn ~= 4.9   (above PEAK -> counts one rep)
//   Z back to 1.0 -> dyn drops under VALLEY -> armed for the next rep

static const float GRAVITY_MS2 = 9.81f;

// EMA smoothing: closer to 1.0 = react faster (noisier); closer to 0 = smoother.
// A bit snappier than 0.25 so the dyn readout tracks the Z slider clearly.
static const float ACCEL_EMA_ALPHA = 0.35f;

// Hysteresis thresholds on |smoothed_magnitude - gravity|, in m/s^2.
// PEAK ~= 0.4 g -> dragging Z from 1.0 up to ~1.5 and back = one clean rep.
// VALLEY ~= 0.15 g -> must return near rest before the next rep can count.
static const float REP_PEAK_MS2   = 4.0f;
static const float REP_VALLEY_MS2 = 1.5f;

// Minimum time between two counted reps (milliseconds).
static const unsigned long MIN_REP_MS = 600;

// How often we poll the IMU while counting (milliseconds).
static const unsigned long IMU_SAMPLE_MS = 50;

// How often we refresh the small "dyn" debug readout (milliseconds).
static const unsigned long DYN_UI_MS = 250;

// ---------------------------------------------------------------------------
// Button debounce
// ---------------------------------------------------------------------------
static const unsigned long BTN_DEBOUNCE_MS = 40;

// ---------------------------------------------------------------------------
// Arturo's starter exercise list (names match workouts.json / README schema)
// ---------------------------------------------------------------------------
static const char* const EXERCISES[] = {
  "incline bench press",
  "flat bench press",
  "pull-ups",
  "chest-supported T-bar rows",
  "barbell squats",
  "RDLs",
  "seated calf raises",
  "standing cable crunches",
  "low back extensions",
};

static const int EXERCISE_COUNT = sizeof(EXERCISES) / sizeof(EXERCISES[0]);

// Schema version written into the JSON (must stay in sync with the viewer).
static const int SCHEMA_VERSION = 1;
