// =============================================================================
// Arturo's DIY wrist rep tracker — Wokwi ESP32-S3 simulation
// =============================================================================
//
// This sketch is meant for someone comfortable in JS/TS but new to C++.
// Comments explain WHY, not only WHAT.
//
// High-level flow (states):
//   CHOOSING  -> pick an exercise (B cycles, A starts set 1)
//   COUNTING  -> IMU counts reps  (A ends set, B ends workout)
//   SET_DONE  -> set saved        (A next set, B back to CHOOSING)
//   DONE      -> JSON printed to Serial; reset the sim to start over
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
// Buttons — active LOW with debounce (beginner-friendly edge detector)
// ---------------------------------------------------------------------------
struct DebouncedButton {
  int pin;
  bool stableDown = false;
  bool lastRawDown = false;
  unsigned long lastChangeMs = 0;
  bool pressedEdge = false;  // true for one loop after a press

  void begin(int gpio) {
    pin = gpio;
    pinMode(pin, INPUT_PULLUP);
  }

  void update(unsigned long nowMs) {
    pressedEdge = false;
    const bool rawDown = digitalRead(pin) == LOW;
    if (rawDown != lastRawDown) {
      lastRawDown = rawDown;
      lastChangeMs = nowMs;
    } else if ((nowMs - lastChangeMs) >= BTN_DEBOUNCE_MS && rawDown != stableDown) {
      stableDown = rawDown;
      if (stableDown) {
        pressedEdge = true;  // just pressed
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
  // If we were mid-set with reps > 0, save that set too so work isn't lost.
  if (g_state == AppState::Counting && g_reps.reps() > 0) {
    g_log.addSet(currentExerciseName(), g_reps.reps());
  }
  g_log.endWorkout();
  g_log.printJsonToSerial();
  g_state = AppState::Done;
  Serial.println(F("[state] DONE"));
  screenShowWorkoutDone();
}

// ---------------------------------------------------------------------------
// setup / loop
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("=== Wokwi rep-counter (ESP32-S3) ==="));
  Serial.println(F("A = confirm / end set / next set"));
  Serial.println(F("B = cycle exercise / end workout"));
  Serial.println(F("While COUNTING: drag MPU6050 Z from 1.0 -> ~1.5 -> 1.0 for one rep."));
  Serial.println();

  // Buttons before the (slower) display init so pull-ups are ready early.
  g_btnA.begin(PIN_BTN_A);
  g_btnB.begin(PIN_BTN_B);

  screenBegin();

  if (!imuBegin()) {
    // Still show UI so buttons/Serial remain usable while debugging wiring.
    Serial.println(F("[warn] continuing without a working IMU"));
  }

  g_log.beginNewWorkout();
  enterChoosing();
}

void loop() {
  const unsigned long now = millis();

  // Always poll buttons first — never starve input behind a redraw.
  g_btnA.update(now);
  g_btnB.update(now);

  switch (g_state) {
    case AppState::Choosing: {
      if (g_btnB.pressedEdge) {
        g_exerciseIndex = (g_exerciseIndex + 1) % EXERCISE_COUNT;
        Serial.print(F("[btn] B -> next exercise: "));
        Serial.println(currentExerciseName());
        // Partial update only — full clear would feel laggy when cycling.
        screenUpdateChoosingExercise(currentExerciseName(), g_exerciseIndex, EXERCISE_COUNT);
      }
      if (g_btnA.pressedEdge) {
        Serial.print(F("[btn] A -> start set "));
        Serial.println(g_setNumber);
        if (!g_log.isActive()) {
          g_log.beginNewWorkout();
        }
        enterCounting();
      }
      break;
    }

    case AppState::Counting: {
      if (g_btnB.pressedEdge) {
        Serial.println(F("[btn] B -> end workout"));
        finishWorkout();
        break;
      }
      if (g_btnA.pressedEdge) {
        Serial.print(F("[btn] A -> end set ("));
        Serial.print(g_reps.reps());
        Serial.println(F(" reps)"));
        g_log.addSet(currentExerciseName(), g_reps.reps());
        enterSetDone();
        break;
      }

      // Sample IMU on a fixed cadence (not every loop) so timing is predictable.
      if (now - g_lastImuMs >= IMU_SAMPLE_MS) {
        g_lastImuMs = now;
        AccelSample sample;
        if (imuReadAccel(sample)) {
          const bool counted = g_reps.update(sample, now);
          if (counted) {
            // Partial: only the big number, not a full-screen wipe.
            screenUpdateRepCount(g_reps.reps());
            Serial.print(F("[rep] #"));
            Serial.println(g_reps.reps());
          }
          if (now - g_lastUiMs >= DYN_UI_MS) {
            g_lastUiMs = now;
            const float dyn = g_reps.lastDynamic();
            // Skip redraw if the value barely moved (cuts SPI traffic further).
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
      if (g_btnA.pressedEdge) {
        g_setNumber++;
        Serial.print(F("[btn] A -> next set "));
        Serial.println(g_setNumber);
        enterCounting();
      }
      if (g_btnB.pressedEdge) {
        Serial.println(F("[btn] B -> change exercise"));
        g_setNumber = 1;
        enterChoosing();
      }
      break;
    }

    case AppState::Done: {
      // Idle. Reset the Wokwi sim (or press the ESP reset) to start again.
      delay(50);
      break;
    }
  }
}
