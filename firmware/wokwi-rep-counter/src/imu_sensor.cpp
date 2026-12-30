//
// imu_sensor.cpp — MPU6050 implementation (Wokwi stand-in for BMI270).
//
// Real M5StickS3 change list:
//   - #include the M5 / BMI270 library instead of Adafruit_MPU6050
//   - Keep the AccelSample units in m/s^2 so rep_detector stays untouched
//   - Wire / I2C pins will already be set up by the M5 board support package;
//     you may not need Wire.begin(SDA, SCL) yourself

#include "imu_sensor.h"
#include "config.h"

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

static Adafruit_MPU6050 g_mpu;

bool imuBegin() {
  // On ESP32, Wire.begin(SDA, SCL) selects which GPIOs are the I2C bus.
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  if (!g_mpu.begin()) {
    Serial.println(F("[imu] MPU6050 not found — check diagram.json wiring"));
    return false;
  }

  // ±8g is plenty for gym motion and leaves headroom above 1g gravity.
  g_mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  g_mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println(F("[imu] MPU6050 ready (BMI270 stand-in)"));
  return true;
}

bool imuReadAccel(AccelSample& out) {
  sensors_event_t a, g, temp;
  // Adafruit's getEvent fills acceleration in m/s^2 (not raw g counts).
  g_mpu.getEvent(&a, &g, &temp);

  out.x = a.acceleration.x;
  out.y = a.acceleration.y;
  out.z = a.acceleration.z;
  return true;
}
