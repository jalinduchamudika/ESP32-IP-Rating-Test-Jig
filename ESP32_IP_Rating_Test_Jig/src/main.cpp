// ============================================================================
//  ESP32 IP RATING TEST JIG
//  Dual-core firmware for automated Ingress Protection (IP) water & angle testing
//
//  Hardware Modules:
//    - Stepper Driver : TB6600 (1/16 microstepping = 3200 pulses/rev) + NEMA Stepper
//    - Water Flow     : YF-S201 Hall-Effect Flow Sensor (via 5V-to-3.3V level shifter)
//    - IMU / Angle    : MPU6050 (GY-521) 6-Axis Accelerometer & Gyroscope
//    - Display        : SH1107 1.3" 128x128 I2C OLED Display
//    - Controls       : 3 Tactical Push Buttons + Dual-Mode Wi-Fi Web Dashboard
// ============================================================================

#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>

#include "config.h"
#include "shared_state.h"
#include "stepper_motor.h"
#include "buttons_serial.h"
#include "flow_sensor.h"
#include "imu_sensor.h"
#include "oled_display.h"
#include "wifi_web.h"

Preferences prefs;

// Core 0 task: polls MPU6050 IMU, updates YF-S201 flow telemetry, refreshes OLED, and saves NVS settings
void mainTask(void* arg) {
  Wire.begin(I2C_SDA, I2C_SCL);
  vTaskDelay(pdMS_TO_TICKS(100));

  imuOk = startImu();
  initDisplay();
  vTaskDelay(pdMS_TO_TICKS(3000));

  initFlowSensor();

  unsigned long lastImu   = 0;
  unsigned long lastFlow  = millis();
  unsigned long lastDraw  = 0;
  unsigned long lastPrint = 0;
  unsigned long lastTry   = 0;

  for (;;) {
    unsigned long now = millis();

    // Sample IMU at 50 Hz; retry initialization every 5 s if disconnected
    if (imuOk) {
      if (now - lastImu >= 20) {
        lastImu = now;
        readAngles(prefs);
      }
    } else if (now - lastTry >= 5000) {
      lastTry = now;
      imuOk = startImu();
    }

    // Persist default RPM to ESP32 NVS Flash when requested
    if (saveRpmRequested) {
      prefs.begin("jig", false);
      prefs.putFloat("rpm", setRpm);
      prefs.end();
      saveRpmRequested = false;
      setMessage("RPM SAVED");
    }

    // Update flow rate and cumulative volume once per second
    if (now - lastFlow >= 1000) {
      lastFlow = now;
      updateFlow();
    }

    // Drive over-flow warning output and motor activity LED
    digitalWrite(ALERT_PIN, (flowAlarm && ((now / 125) % 2)) ? HIGH : LOW);
    digitalWrite(LED_PIN, actualRpm > 0 ? HIGH : LOW);

    // Refresh SH1107 OLED at 5 Hz
    if (now - lastDraw >= 200) {
      lastDraw = now;
      drawDashboard();
    }

    // Output periodic telemetry log to Serial Monitor (1 Hz)
    if (now - lastPrint >= 1000) {
      lastPrint = now;
      Serial.printf("%s | rpm %.1f | steps %lu | flow %.2f L/min | roll %.1f pitch %.1f\n",
                    stateText(), (float)actualRpm, (unsigned long)stepCount,
                    (float)flowRate, (float)rollShown, (float)pitchShown);
    }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(ALERT_PIN, OUTPUT);
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_UP,    INPUT_PULLUP);
  pinMode(BTN_DOWN,  INPUT_PULLUP);

  // Restore saved RPM and angle zero offsets from non-volatile memory
  prefs.begin("jig", true);
  setRpm    = constrain(prefs.getFloat("rpm", DEFAULT_RPM), MIN_RPM, MAX_RPM);
  rollZero  = prefs.getFloat("rz", 0.0f);
  pitchZero = prefs.getFloat("pz", 0.0f);
  prefs.end();

  runEnabled = AUTO_START;

  // Pin pulse generation exclusively to Core 1; run sensors, UI, and Wi-Fi on Core 0
  xTaskCreatePinnedToCore(motorTask, "motor", 4096,  nullptr, 10, nullptr, 1);
  xTaskCreatePinnedToCore(inputTask, "input", 4096,  nullptr, 3,  nullptr, 0);
  xTaskCreatePinnedToCore(mainTask,  "main",  8192,  nullptr, 2,  nullptr, 0);
  xTaskCreatePinnedToCore(webTask,   "web",   10240, nullptr, 1,  nullptr, 0);
  xTaskCreatePinnedToCore(modeTask,  "mode",  4096,  nullptr, 2,  nullptr, 0);

  vTaskDelete(NULL);
}

void loop() {}
