#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
// DEVICE IDENTITY & NETWORK SETTINGS
// ============================================================================
const char* const JIG_LINE1 = "IP RATING";
const char* const JIG_LINE2 = "TEST JIG";

// Local Wi-Fi router credentials (2.4 GHz band only)
const char* const WIFI_SSID = "IP Rating";
const char* const WIFI_PASS = "IP Rating";

// Fallback Access Point credentials (accessible at http://192.168.4.1)
const char* const AP_SSID   = "StepperJig";
const char* const AP_PASS   = "12345678";

// ============================================================================
// GPIO PIN MAPPING (ESP32)
// ============================================================================
constexpr int STEP_PIN  = 26;   // TB6600 PUL+
constexpr int DIR_PIN   = 27;   // TB6600 DIR+
constexpr int BTN_START = 18;   // Start / Stop / Zero button (Active LOW)
constexpr int BTN_UP    = 19;   // Increase RPM / Mode IP2100 button (Active LOW)
constexpr int BTN_DOWN  = 23;   // Decrease RPM / Mode IP2200 button (Active LOW)
constexpr int FLOW_PIN  = 34;   // YF-S201 Water Flow Sensor pulse input (via level shifter)
constexpr int ALERT_PIN = 4;    // Over-flow warning LED / buzzer output
constexpr int LED_PIN   = 2;    // Onboard ESP32 status LED
constexpr int I2C_SDA   = 21;   // Shared I2C Data (SH1107 OLED & MPU6050 IMU)
constexpr int I2C_SCL   = 22;   // Shared I2C Clock (SH1107 OLED & MPU6050 IMU)

// ============================================================================
// STEPPER MOTOR & TB6600 DRIVER SETTINGS
// ============================================================================
constexpr bool  AUTO_START      = true;   // Start rotating immediately on power-up
constexpr int   PULSES_PER_REV  = 3200;   // Must match TB6600 DIP switches (1/16 microstepping: S1=OFF, S2=OFF, S3=ON)
constexpr float DEFAULT_RPM     = 1.0f;
constexpr float MIN_RPM         = 1.0f;
constexpr float MAX_RPM         = 300.0f;
constexpr float RPM_STEP        = 1.0f;   // RPM increment per button press
constexpr float START_RPM       = 0.5f;   // Minimum creep speed during acceleration/deceleration
constexpr float ACCEL_RPM_PER_S = 5.0f;   // Acceleration ramp rate (RPM per second)

// ============================================================================
// WATER FLOW SENSOR SETTINGS (YF-S201)
// ============================================================================
constexpr float    FLOW_HZ_PER_LPM = 7.5f;   // Calibration factor: Frequency (Hz) = 7.5 * Flow Rate (L/min)
constexpr uint32_t FLOW_MIN_GAP_US = 2000;   // Debounce window: ignore pulses closer than 2 ms
constexpr uint32_t FLOW_MIN_PULSES = 5;      // Minimum pulses per second required to register active flow
constexpr float    FLOW_ALARM_LPM  = 25.0f;  // Safety threshold (L/min) that triggers visual/audible warning

// ============================================================================
// IMU INCLINOMETER SETTINGS (MPU6050 / GY-521)
// ============================================================================
constexpr int   ANGLE_DECIMALS = 0;      // 0 = whole integer degrees, 1 = one decimal place
constexpr float ANGLE_SMOOTH   = 0.2f;   // Low-pass filter weight (0.05 = heavy smoothing, 1.0 = raw)

// ============================================================================
// AUTOMATED IP TEST MODE PARAMETERS
// ============================================================================
constexpr unsigned long MODE_LONG_PRESS_MS          = 2000; // Hold duration (ms) to trigger automated modes
constexpr float         MODE_IP2100_RPM             = 1.0f; // Continuous rotation speed for IP2100
constexpr uint32_t      MODE_IP2100_SECONDS         = 600;  // Total test duration: 10 minutes (600 s)
constexpr uint32_t      MODE_IP2100_COUNTDOWN_SECONDS = 10; // Pre-test countdown delay (seconds)

constexpr uint32_t      IP2200_HOLD_SECONDS         = 150;  // Dwell time at each angle: 2.5 minutes (150 s)
constexpr int           IP2200_STEP_DEG             = 90;   // Angular increment per stage (degrees)
constexpr int           IP2200_STAGE_COUNT          = 5;    // 5 dwell positions: 0, 90, 180, 270, and 360 degrees
constexpr float         IP2200_MOVE_RPM             = 1.0f; // Rotation speed when indexing between positions

#endif
