#pragma once
//
// rep_detector — simple, explainable rep counting from acceleration.
//
// Idea in one sentence:
//   Smooth the acceleration magnitude, watch how far it moves away from
//   gravity, and count a peak when it crosses a high threshold — but only
//   after it has come back down (hysteresis) and enough time has passed.

#include <Arduino.h>
#include "config.h"
#include "imu_sensor.h"

class RepDetector {
 public:
  // Call when a new set starts so old state cannot leak into the next set.
  void reset();

  // Feed one accelerometer sample. Returns true if THIS sample counted a rep.
  bool update(const AccelSample& sample, unsigned long nowMs);

  int reps() const { return reps_; }

  // Latest |smoothed_magnitude - gravity| — handy for on-screen debug.
  float lastDynamic() const { return lastDynamic_; }

 private:
  enum class Phase {
    WaitingForPeak,   // armed: looking for motion above REP_PEAK_MS2
    WaitingForValley  // just counted: wait until motion settles below valley
  };

  Phase phase_ = Phase::WaitingForPeak;
  float smoothedMag_ = GRAVITY_MS2;  // start near 1g so the first sample is calm
  float lastDynamic_ = 0.0f;
  int reps_ = 0;
  unsigned long lastRepMs_ = 0;
  bool hasSmoothed_ = false;
};
