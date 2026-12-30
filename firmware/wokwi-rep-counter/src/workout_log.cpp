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
  const unsigned long totalSec =
      (unsigned long)SIM_BASE_EPOCH_OFFSET_SEC + (millis() / 1000UL);
  const unsigned long secOfDay = totalSec % 86400UL;
  const int hh = (int)(secOfDay / 3600UL);
  const int mm = (int)((secOfDay % 3600UL) / 60UL);
  const int ss = (int)(secOfDay % 60UL);

  char buf[32];
  snprintf(buf, sizeof(buf), "%sT%02d:%02d:%02dZ", SIM_BASE_DATE, hh, mm, ss);
  return String(buf);
}

String WorkoutLog::dateFromIso(const String& iso) {
  if (iso.length() >= 10) {
    return iso.substring(0, 10);
  }
  return String(SIM_BASE_DATE);
}

String WorkoutLog::makeId(const String& iso) {
  // Match the sample style: wk_YYYYMMDD_HHMM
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

void WorkoutLog::clearWorkout(WorkoutRecord& w) {
  w.id = "";
  w.date = "";
  w.startedAt = "";
  w.endedAt = "";
  w.exerciseCount = 0;
  for (int i = 0; i < MAX_EXERCISES; i++) {
    w.exercises[i].name = "";
    w.exercises[i].setCount = 0;
  }
}

void WorkoutLog::beginNewWorkout() {
  clearWorkout(current_);
  current_.startedAt = isoNow();
  current_.date = dateFromIso(current_.startedAt);
  current_.id = makeId(current_.startedAt);
  active_ = true;

  Serial.print(F("[workout] started "));
  Serial.println(current_.id);
}

bool WorkoutLog::addSet(const char* exerciseName, int reps) {
  if (!active_ || reps < 0) {
    return false;
  }

  ExerciseRecord* dest = nullptr;
  if (current_.exerciseCount > 0 &&
      current_.exercises[current_.exerciseCount - 1].name == exerciseName) {
    dest = &current_.exercises[current_.exerciseCount - 1];
  } else {
    if (current_.exerciseCount >= MAX_EXERCISES) {
      Serial.println(F("[workout] too many exercises"));
      return false;
    }
    dest = &current_.exercises[current_.exerciseCount];
    dest->name = exerciseName;
    dest->setCount = 0;
    current_.exerciseCount++;
  }

  if (dest->setCount >= MAX_SETS_PER_EXERCISE) {
    Serial.println(F("[workout] too many sets for this exercise"));
    return false;
  }

  SetRecord& s = dest->sets[dest->setCount];
  s.reps = reps;
  s.at = isoNow();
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
  current_.endedAt = isoNow();
  active_ = false;

  if (historyCount_ < MAX_WORKOUTS) {
    history_[historyCount_] = current_;
    historyCount_++;
  } else {
    Serial.println(F("[workout] history full — latest still printed below"));
  }

  Serial.println(F("[workout] ended"));
}

const char* WorkoutLog::lastWorkoutId() const {
  if (historyCount_ <= 0) {
    return "";
  }
  return history_[historyCount_ - 1].id.c_str();
}

int WorkoutLog::lastWorkoutExerciseCount() const {
  if (historyCount_ <= 0) {
    return 0;
  }
  return history_[historyCount_ - 1].exerciseCount;
}

void WorkoutLog::printWorkoutObject(Stream& out, const WorkoutRecord& w) {
  out.print(F("{"));
  out.print(F("\"id\":\""));
  out.print(w.id);
  out.print(F("\","));
  out.print(F("\"date\":\""));
  out.print(w.date);
  out.print(F("\","));
  out.print(F("\"startedAt\":\""));
  out.print(w.startedAt);
  out.print(F("\","));
  out.print(F("\"endedAt\":\""));
  out.print(w.endedAt);
  out.print(F("\","));
  out.print(F("\"exercises\":["));

  for (int e = 0; e < w.exerciseCount; e++) {
    if (e > 0) {
      out.print(',');
    }
    const ExerciseRecord& ex = w.exercises[e];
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
  if (historyCount_ > 0) {
    Serial.println(F("========== LATEST WORKOUT OBJECT =========="));
    printWorkoutObject(Serial, history_[historyCount_ - 1]);
    Serial.println();
  }

  Serial.println(F("========== FULL workouts.json =========="));
  Serial.print(F("{\"schemaVersion\":"));
  Serial.print(SCHEMA_VERSION);
  Serial.print(F(",\"workouts\":["));
  for (int i = 0; i < historyCount_; i++) {
    if (i > 0) {
      Serial.print(',');
    }
    printWorkoutObject(Serial, history_[i]);
  }
  // If history was full we still want the just-ended workout visible: it lives
  // in current_ but was not archived. Include it when not already in history.
  if (!active_ && historyCount_ >= MAX_WORKOUTS && current_.id.length() > 0) {
    bool already = false;
    for (int i = 0; i < historyCount_; i++) {
      if (history_[i].id == current_.id) {
        already = true;
        break;
      }
    }
    if (!already) {
      if (historyCount_ > 0) {
        Serial.print(',');
      }
      printWorkoutObject(Serial, current_);
    }
  }
  Serial.println(F("]}"));
  Serial.println(F("========================================"));
  Serial.println();
}
