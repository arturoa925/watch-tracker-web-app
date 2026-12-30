#pragma once
//
// workout_log — in-memory workout that serializes to the viewer's JSON schema.
//
// Schema (must match ../../README.md and workouts.json exactly):
// {
//   "schemaVersion": 1,
//   "workouts": [ { id, date, startedAt, endedAt, exercises: [ { name, sets: [ { reps, at? } ] } ] } ]
// }

#include <Arduino.h>

// Limits keep the beginner code simple (fixed arrays, no heap fragmentation).
static const int MAX_EXERCISES = 12;
static const int MAX_SETS_PER_EXERCISE = 10;

struct SetRecord {
  int reps = 0;
  String at;  // ISO-8601; may be empty (optional in the schema)
};

struct ExerciseRecord {
  String name;
  SetRecord sets[MAX_SETS_PER_EXERCISE];
  int setCount = 0;
};

class WorkoutLog {
 public:
  void beginNewWorkout();

  // Append a finished set. Creates the exercise entry if this is the first set
  // for that name in the current streak of the same exercise.
  // Returns false if we ran out of slots.
  bool addSet(const char* exerciseName, int reps);

  void endWorkout();

  // Print one workout object, then the full {"schemaVersion":1,"workouts":[...]}
  // document that the static viewer expects.
  void printJsonToSerial() const;

  bool isActive() const { return active_; }
  int exerciseCount() const { return exerciseCount_; }

 private:
  bool active_ = false;
  String id_;
  String date_;
  String startedAt_;
  String endedAt_;
  ExerciseRecord exercises_[MAX_EXERCISES];
  int exerciseCount_ = 0;

  // Wall-clock helpers. Wokwi has no RTC/NTP, so we synthesize timestamps
  // from a fixed base date + millis(). Real Stick: replace with NTP time.
  static String isoNow();
  static String makeId(const String& iso);
  static String dateFromIso(const String& iso);

  void printWorkoutObject(Stream& out) const;
};
