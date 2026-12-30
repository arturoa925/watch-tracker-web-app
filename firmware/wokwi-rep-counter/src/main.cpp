// =============================================================================
// Arturo's DIY wrist rep tracker — Wokwi ESP32-S3 simulation
// =============================================================================
//
// This sketch is meant for someone comfortable in JS/TS but new to C++.
// Comments explain WHY, not only WHAT.
//
// High-level flow (states):
//   CHOOSING  -> B short cycles exercise, A starts a set
//               B long (~1s) ends the workout
//   COUNTING  -> IMU counts reps; A ends set
//               B short saves set (if reps>0) and returns to CHOOSING
//               B long ends the workout
//   SET_DONE  -> A next set; B short -> CHOOSING; B long ends workout
//   DONE      -> summary on screen; A starts a NEW workout (no sim reset)
//
// Hardware stand-ins (see diagram.json + wrappers):
//   MPU6050  -> future BMI270 on M5StickS3   (imu_sensor.*)
//   ILI9341  -> future 135x240 ST7789        (screen.*)
//   2 buttons -> Stick Button A / Button B
//
// No Wi-Fi yet. No LittleFS yet (see TODO in workout_log.cpp).

#include <Arduino.h>
#include <math.h>

#include "config.h"
#include "imu_sensor.h"
#include "screen.h"
#include "rep_detector.h"
#include "workout_log.h"

// ---------------------------------------------------------------------------
// App state machine
// ---------------------------------------------------------------------------
enum class AppState {
  Choosing,
  Counting,
  SetDone,
  Done
};

static AppState g_state = AppState::Choosing;
static int g_exerciseIndex = 0;
static int g_setNumber = 1;  // 1-based for humans
static RepDetector g_reps;
static WorkoutLog g_log;
static unsigned long g_lastImuMs = 0;
static unsigned long g_lastUiMs = 0;
static float g_lastDrawnDyn = -1.0f;

// ---------------------------------------------------------------------------
// Buttons — short vs long press
// ---------------------------------------------------------------------------
// A: short only. Fires on press (down) for snappy confirms.
// B: short on release IF a long press did not already fire; long fires once
//    after BTN_LONG_PRESS_MS while still held. That way long never also
//    triggers the short action.
//
struct DebouncedButton {
  int pin = -1;
  bool enableLongPress = false;

  bool stableDown = false;
  bool lastRawDown = false;
  unsigned long lastChangeMs = 0;
  unsigned long downSinceMs = 0;
  bool longFired = false;

  bool shortPress = false;  // true for one loop
  bool longPress = false;   // true for one loop

  void begin(int gpio, bool longPressEnabled) {
    pin = gpio;
    enableLongPress = longPressEnabled;
    pinMode(pin, INPUT_PULLUP);
  }

  void update(unsigned long nowMs) {
    shortPress = false;
    longPress = false;

    const bool rawDown = digitalRead(pin) == LOW;
    if (rawDown != lastRawDown) {
      lastRawDown = rawDown;
      lastChangeMs = nowMs;
      return;  // wait for debounce window
    }

    if ((nowMs - lastChangeMs) < BTN_DEBOUNCE_MS) {
      return;
    }

    if (rawDown == stableDown) {
      // Still in same stable state — maybe long-press while held.
      if (stableDown && enableLongPress && !longFired &&
          (nowMs - downSinceMs) >= BTN_LONG_PRESS_MS) {
        longPress = true;
        longFired = true;
      }
      return;
    }

    // Stable state changed after debounce.
    const bool wentDown = rawDown;
    stableDown = rawDown;

    if (wentDown) {
      downSinceMs = nowMs;
      longFired = false;
      if (!enableLongPress) {
        // Button A: fire short immediately on press.
        shortPress = true;
      }
    } else {
      // Released.
      if (enableLongPress && !longFired) {
        // Button B short: only if long never fired during this hold.
        shortPress = true;
      }
    }
  }
};

static DebouncedButton g_btnA;
static DebouncedButton g_btnB;

static const char* currentExerciseName() {
  return EXERCISES[g_exerciseIndex];
}

static void enterChoosing() {
  g_state = AppState::Choosing;
  Serial.println(F("[state] CHOOSING"));
  screenShowChoosing(currentExerciseName(), g_exerciseIndex, EXERCISE_COUNT);
}

static void enterCounting() {
  g_state = AppState::Counting;
  g_reps.reset();
  g_lastImuMs = 0;
  g_lastUiMs = 0;
  g_lastDrawnDyn = -1.0f;
  Serial.print(F("[state] COUNTING set "));
  Serial.print(g_setNumber);
  Serial.print(F(" ("));
  Serial.print(currentExerciseName());
  Serial.println(F(")"));
  screenShowCounting(currentExerciseName(), g_setNumber, g_reps.reps());
}

static void enterSetDone() {
  g_state = AppState::SetDone;
  Serial.print(F("[state] SET_DONE set "));
  Serial.print(g_setNumber);
  Serial.print(F(" = "));
  Serial.print(g_reps.reps());
  Serial.println(F(" reps"));
  screenShowSetDone(currentExerciseName(), g_setNumber, g_reps.reps());
}

static void finishWorkout() {
  // Save an in-progress counting set if it has reps.
  if (g_state == AppState::Counting && g_reps.reps() > 0) {
    g_log.addSet(currentExerciseName(), g_reps.reps());
  }
  if (g_log.isActive()) {
    g_log.endWorkout();
    g_log.printJsonToSerial();
  }
  g_state = AppState::Done;
  Serial.println(F("[state] DONE"));
  screenShowWorkoutDone(g_log.lastWorkoutId(), g_log.lastWorkoutExerciseCount(),
                         g_log.finishedWorkoutCount());
}

static void startFreshWorkout() {
  g_setNumber = 1;
  g_log.beginNewWorkout();
  enterChoosing();
}

// ---------------------------------------------------------------------------
// setup / loop
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("=== Wokwi rep-counter (ESP32-S3) ==="));
  Serial.println(F("A short  = start / end set / next set / new workout"));
  Serial.println(F("B short  = cycle exercise / change exercise"));
  Serial.println(F("B hold 1s = end workout (from Choosing/Counting/SetDone)"));
  Serial.println(F("While COUNTING: drag MPU6050 Z from 1.0 -> ~1.5 -> 1.0 for one rep."));
  Serial.println();

  g_btnA.begin(PIN_BTN_A, /*longPressEnabled=*/false);
  g_btnB.begin(PIN_BTN_B, /*longPressEnabled=*/true);

  screenBegin();

  if (!imuBegin()) {
    Serial.println(F("[warn] continuing without a working IMU"));
  }

  startFreshWorkout();
}

void loop() {
  const unsigned long now = millis();

  // Always poll buttons first — never starve input behind a redraw.
  g_btnA.update(now);
  g_btnB.update(now);

  // B long-press ends the workout from any active (non-Done) state.
  if (g_state != AppState::Done && g_btnB.longPress) {
    Serial.println(F("[btn] B long -> end workout"));
    finishWorkout();
    return;
  }

  switch (g_state) {
    case AppState::Choosing: {
      if (g_btnB.shortPress) {
        g_exerciseIndex = (g_exerciseIndex + 1) % EXERCISE_COUNT;
        Serial.print(F("[btn] B short -> next exercise: "));
        Serial.println(currentExerciseName());
        screenUpdateChoosingExercise(currentExerciseName(), g_exerciseIndex, EXERCISE_COUNT);
      }
      if (g_btnA.shortPress) {
        Serial.print(F("[btn] A short -> start set "));
        Serial.println(g_setNumber);
        if (!g_log.isActive()) {
          g_log.beginNewWorkout();
        }
        enterCounting();
      }
      break;
    }

    case AppState::Counting: {
      if (g_btnB.shortPress) {
        // Save only if there are reps, then jump to Choosing to switch exercises.
        Serial.println(F("[btn] B short -> change exercise"));
        if (g_reps.reps() > 0) {
          g_log.addSet(currentExerciseName(), g_reps.reps());
        }
        g_setNumber = 1;
        enterChoosing();
        break;
      }
      if (g_btnA.shortPress) {
        Serial.print(F("[btn] A short -> end set ("));
        Serial.print(g_reps.reps());
        Serial.println(F(" reps)"));
        g_log.addSet(currentExerciseName(), g_reps.reps());
        enterSetDone();
        break;
      }

      if (now - g_lastImuMs >= IMU_SAMPLE_MS) {
        g_lastImuMs = now;
        AccelSample sample;
        if (imuReadAccel(sample)) {
          const bool counted = g_reps.update(sample, now);
          if (counted) {
            screenUpdateRepCount(g_reps.reps());
            Serial.print(F("[rep] #"));
            Serial.println(g_reps.reps());
          }
          if (now - g_lastUiMs >= DYN_UI_MS) {
            g_lastUiMs = now;
            const float dyn = g_reps.lastDynamic();
            if (fabsf(dyn - g_lastDrawnDyn) >= 0.15f) {
              g_lastDrawnDyn = dyn;
              screenShowDebugMag(dyn);
            }
          }
        }
      }
      break;
    }

    case AppState::SetDone: {
      if (g_btnA.shortPress) {
        g_setNumber++;
        Serial.print(F("[btn] A short -> next set "));
        Serial.println(g_setNumber);
        enterCounting();
      }
      if (g_btnB.shortPress) {
        Serial.println(F("[btn] B short -> change exercise"));
        g_setNumber = 1;
        enterChoosing();
      }
      break;
    }

    case AppState::Done: {
      if (g_btnA.shortPress) {
        Serial.println(F("[btn] A short -> new workout"));
        startFreshWorkout();
      }
      // Soft idle — keep polling buttons (no long delay that feels frozen).
      delay(10);
      break;
    }
  }
}
