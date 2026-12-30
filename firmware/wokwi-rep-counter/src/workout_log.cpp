//
// workout_log.cpp — build JSON that the static viewer can load unchanged.
//
// TODO (nice-to-have): persist to LittleFS on the Stick.
//   Wokwi's default application-only flash image has no LittleFS partition,
//   so we keep everything in RAM and print to Serial for now. On real
//   hardware: create a LittleFS partition, File f = LittleFS.open(...),
//   write the same JSON string, and later serve it over Wi-Fi.

#include "workout_log.h"
#include "config.h"

// Fixed "session start" anchor for the simulator. Adding millis()/1000 gives
// unique-enough timestamps within one sim run without needing NTP.
static const char* SIM_BASE_DATE = "2026-12-30";
static const long SIM_BASE_EPOCH_OFFSET_SEC = 17 * 3600 + 0 * 60;  // 17:00:00Z

String WorkoutLog::isoNow() {
  // Build YYYY-MM-DDTHH:MM:SSZ from base + uptime.
  // Not real wall clock — good enough for schema practice in Wokwi.
  const unsigned long totalSec = (unsigned long)SIM_BASE_EPOCH_OFFSET_SEC + (millis() / 1000UL);
  const unsigned long secOfDay = totalSec % 86400UL;
  const int hh = (int)(secOfDay / 3600UL);
  const int mm = (int)((secOfDay % 3600UL) / 60UL);
  const int ss = (int)(secOfDay % 60UL);

  char buf[32];
  snprintf(buf, sizeof(buf), "%sT%02d:%02d:%02dZ", SIM_BASE_DATE, hh, mm, ss);
  return String(buf);
}

String WorkoutLog::dateFromIso(const String& iso) {
  // "2026-12-30T17:45:00Z" -> "2026-12-30"
  if (iso.length() >= 10) {
    return iso.substring(0, 10);
  }
  return String(SIM_BASE_DATE);
}

String WorkoutLog::makeId(const String& iso) {
  // Match the sample style: wk_YYYYMMDD_HHMM
  // iso = 2026-12-30T17:45:00Z
  char buf[24];
  if (iso.length() >= 16) {
    snprintf(buf, sizeof(buf), "wk_%c%c%c%c%c%c%c%c_%c%c%c%c",
             iso[0], iso[1], iso[2], iso[3],
             iso[5], iso[6], iso[8], iso[9],
             iso[11], iso[12], iso[14], iso[15]);
  } else {
    snprintf(buf, sizeof(buf), "wk_sim_%lu", millis());
  }
  return String(buf);
}

void WorkoutLog::beginNewWorkout() {
  for (int i = 0; i < MAX_EXERCISES; i++) {
    exercises_[i].name = "";
    exercises_[i].setCount = 0;
  }
  exerciseCount_ = 0;
  startedAt_ = isoNow();
  date_ = dateFromIso(startedAt_);
  id_ = makeId(startedAt_);
  endedAt_ = "";
  active_ = true;

  Serial.print(F("[workout] started "));
  Serial.println(id_);
}

bool WorkoutLog::addSet(const char* exerciseName, int reps) {
  if (!active_ || reps < 0) {
    return false;
  }

  // If the last exercise is the same name, append another set to it.
  // Otherwise start a new exercise entry (viewer shows exercises in order).
  ExerciseRecord* dest = nullptr;
  if (exerciseCount_ > 0 && exercises_[exerciseCount_ - 1].name == exerciseName) {
    dest = &exercises_[exerciseCount_ - 1];
  } else {
    if (exerciseCount_ >= MAX_EXERCISES) {
      Serial.println(F("[workout] too many exercises"));
      return false;
    }
    dest = &exercises_[exerciseCount_];
    dest->name = exerciseName;
    dest->setCount = 0;
    exerciseCount_++;
  }

  if (dest->setCount >= MAX_SETS_PER_EXERCISE) {
    Serial.println(F("[workout] too many sets for this exercise"));
    return false;
  }

  SetRecord& s = dest->sets[dest->setCount];
  s.reps = reps;
  s.at = isoNow();  // optional field — included so the log is useful later
  dest->setCount++;

  Serial.print(F("[workout] set saved: "));
  Serial.print(exerciseName);
  Serial.print(F(" -> "));
  Serial.print(reps);
  Serial.println(F(" reps"));
  return true;
}

void WorkoutLog::endWorkout() {
  if (!active_) {
    return;
  }
  endedAt_ = isoNow();
  active_ = false;
  Serial.println(F("[workout] ended"));
}

void WorkoutLog::printWorkoutObject(Stream& out) const {
  out.print(F("{"));
  out.print(F("\"id\":\""));
  out.print(id_);
  out.print(F("\","));
  out.print(F("\"date\":\""));
  out.print(date_);
  out.print(F("\","));
  out.print(F("\"startedAt\":\""));
  out.print(startedAt_);
  out.print(F("\","));
  out.print(F("\"endedAt\":\""));
  out.print(endedAt_);
  out.print(F("\","));
  out.print(F("\"exercises\":["));

  for (int e = 0; e < exerciseCount_; e++) {
    if (e > 0) {
      out.print(',');
    }
    const ExerciseRecord& ex = exercises_[e];
    out.print(F("{\"name\":\""));
    out.print(ex.name);
    out.print(F("\",\"sets\":["));
    for (int s = 0; s < ex.setCount; s++) {
      if (s > 0) {
        out.print(',');
      }
      out.print(F("{\"reps\":"));
      out.print(ex.sets[s].reps);
      if (ex.sets[s].at.length() > 0) {
        out.print(F(",\"at\":\""));
        out.print(ex.sets[s].at);
        out.print(F("\""));
      }
      out.print('}');
    }
    out.print(F("]}"));
  }

  out.print(F("]}"));
}

void WorkoutLog::printJsonToSerial() const {
  Serial.println();
  Serial.println(F("========== WORKOUT OBJECT =========="));
  printWorkoutObject(Serial);
  Serial.println();
  Serial.println(F("========== FULL workouts.json =========="));
  // Viewer expects a top-level document with schemaVersion + workouts array.
  // For now we emit a document containing only this session. Later, merge
  // with workouts already stored on flash.
  Serial.print(F("{\"schemaVersion\":"));
  Serial.print(SCHEMA_VERSION);
  Serial.print(F(",\"workouts\":["));
  printWorkoutObject(Serial);
  Serial.println(F("]}"));
  Serial.println(F("========================================"));
  Serial.println();
}
