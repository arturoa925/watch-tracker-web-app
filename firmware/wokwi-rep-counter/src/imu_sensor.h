#pragma once
//
// imu_sensor — tiny wrapper around the accelerometer.
//
// WHY wrap the sensor?
//   The rest of the app only needs "give me acceleration in m/s^2".
//   Today that comes from a Wokwi MPU6050. On the real M5StickS3 it will
//   come from a BMI270. If we keep all MPU6050-specific code HERE, swapping
//   sensors later means editing this pair of files only.

#include <Arduino.h>

struct AccelSample {
  float x;  // m/s^2
  float y;
  float z;
};

// Call once from setup(). Returns false if the chip was not found.
bool imuBegin();

// Read the latest acceleration sample. Returns false on I2C / read failure.
bool imuReadAccel(AccelSample& out);
