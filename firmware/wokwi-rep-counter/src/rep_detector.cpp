//
// rep_detector.cpp — threshold + hysteresis + debounce.
//
// WHY this algorithm (and not ML / peak-finding libraries)?
//   You can explain every line, tune three constants, and see the "dyn"
//   number on screen while you drag the MPU6050 sliders in Wokwi.
//   Good enough to learn; replace later if the Stick needs something smarter.

#include "rep_detector.h"
#include <math.h>

void RepDetector::reset() {
  phase_ = Phase::WaitingForPeak;
  smoothedMag_ = GRAVITY_MS2;
  lastDynamic_ = 0.0f;
  reps_ = 0;
  lastRepMs_ = 0;
  hasSmoothed_ = false;
}

bool RepDetector::update(const AccelSample& sample, unsigned long nowMs) {
  // 1) Magnitude of the 3-axis acceleration vector.
  //    At rest this is ~9.81 (1g). During a rep it rises and falls.
  const float mag = sqrtf(sample.x * sample.x + sample.y * sample.y + sample.z * sample.z);

  // 2) Exponential moving average — cheap low-pass filter.
  //    smoothed = alpha * new + (1 - alpha) * old
  if (!hasSmoothed_) {
    smoothedMag_ = mag;
    hasSmoothed_ = true;
  } else {
    smoothedMag_ = ACCEL_EMA_ALPHA * mag + (1.0f - ACCEL_EMA_ALPHA) * smoothedMag_;
  }

  // 3) How far are we from quiet standing still?
  lastDynamic_ = fabsf(smoothedMag_ - GRAVITY_MS2);

  bool counted = false;

  if (phase_ == Phase::WaitingForPeak) {
    const bool strongEnough = lastDynamic_ >= REP_PEAK_MS2;
    const bool spacedOut = (lastRepMs_ == 0) || (nowMs - lastRepMs_ >= MIN_REP_MS);

    if (strongEnough && spacedOut) {
      reps_++;
      lastRepMs_ = nowMs;
      phase_ = Phase::WaitingForValley;
      counted = true;
    }
  } else {  // WaitingForValley
    // Hysteresis: require a clearly quieter sample before arming again.
    // Without this, one noisy peak near the threshold would count many times.
    if (lastDynamic_ <= REP_VALLEY_MS2) {
      phase_ = Phase::WaitingForPeak;
    }
  }

  return counted;
}
