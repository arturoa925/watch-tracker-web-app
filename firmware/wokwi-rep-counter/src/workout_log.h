#pragma once
//
// workout_log — in-memory workouts that serialize to the viewer's JSON schema.
//
// Schema (must match ../../README.md and workouts.json exactly):
// {
//   "schemaVersion": 1,
//   "workouts": [ { id, date, startedAt, endedAt, exercises: [ { name, sets: [ { reps, at? } ] } ] } ]
// }
//
// We keep a small history of finished workouts so "Done -> A: new workout"
// can start another session without resetting the sim, and Serial can print
// the full workouts.json document for everything so far.

#include <Arduino.h>

// Limits keep the beginner code simple (fixed arrays, no heap fragmentation).
static const int MAX_WORKOUTS = 8;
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

struct WorkoutRecord {
  String id;
  String date;
  String startedAt;
  String endedAt;
  ExerciseRecord exercises[MAX_EXERCISES];
  int exerciseCount = 0;
};

class WorkoutLog {
 public:
  void beginNewWorkout();

  // Append a finished set. Creates the exercise entry if this is the first set
  // for that name in the current streak of the same exercise.
  // Returns false if we ran out of slots.
  bool addSet(const char* exerciseName, int reps);

  // Finalize the active workout and archive it into history (if there is room).
  void endWorkout();

  // Print the latest finished workout object, then the full workouts.json
  // document for every archived workout in this sim session.
  void printJsonToSerial() const;

  bool isActive() const { return active_; }
  int exerciseCount() const { return current_.exerciseCount; }
  int finishedWorkoutCount() const { return historyCount_; }
  // Safe to call after endWorkout(); empty string if history is empty.
  const char* lastWorkoutId() const;
  int lastWorkoutExerciseCount() const;

 private:
  bool active_ = false;
  WorkoutRecord current_;
  WorkoutRecord history_[MAX_WORKOUTS];
  int historyCount_ = 0;

  // Wall-clock helpers. Wokwi has no RTC/NTP, so we synthesize timestamps
  // from a fixed base date + millis(). Real Stick: replace with NTP time.
  static String isoNow();
  static String makeId(const String& iso);
  static String dateFromIso(const String& iso);

  static void clearWorkout(WorkoutRecord& w);
  static void printWorkoutObject(Stream& out, const WorkoutRecord& w);
};
