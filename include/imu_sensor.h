#ifndef IMU_SENSOR_H
#define IMU_SENSOR_H

#include <Preferences.h>

// Initialize MPU6050 (GY-521) 6-axis accelerometer/gyroscope over I2C
bool startImu();

// Sample accelerometer axes, compute low-pass filtered roll/pitch angles, and handle zero calibration
void readAngles(Preferences& prefs);

#endif
