#include "imu_sensor.h"
#include "config.h"
#include "shared_state.h"
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

static Adafruit_MPU6050 mpu;

bool startImu() {
  if (!mpu.begin(0x68, &Wire)) return false;
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  return true;
}

void readAngles(Preferences& prefs) {
  static bool first = true;
  static float rollF = 0.0f, pitchF = 0.0f;

  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  float ax = a.acceleration.x;
  float ay = a.acceleration.y;
  float az = a.acceleration.z;
  axRaw = ax; ayRaw = ay; azRaw = az;

  if (fabsf(ax) + fabsf(ay) + fabsf(az) < 1.0f) {
    imuReadOk = false;
    return;
  }
  imuReadOk = true;

  float roll  = atan2f(ay, az) * RAD_TO_DEG;
  float pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;

  if (first) {
    rollF = roll;
    pitchF = pitch;
    first = false;
  }
  rollF  += ANGLE_SMOOTH * (roll  - rollF);
  pitchF += ANGLE_SMOOTH * (pitch - pitchF);

  if (zeroRequested) {
    rollZero = rollF;
    pitchZero = pitchF;
    prefs.begin("jig", false);
    prefs.putFloat("rz", rollZero);
    prefs.putFloat("pz", pitchZero);
    prefs.end();
    zeroRequested = false;
    setMessage("ANGLE ZEROED");
  }

  float scale = (ANGLE_DECIMALS == 0) ? 1.0f : 10.0f;
  rollShown  = roundf((rollF  - rollZero)  * scale) / scale;
  pitchShown = roundf((pitchF - pitchZero) * scale) / scale;
}
