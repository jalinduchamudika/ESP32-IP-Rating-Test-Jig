#include "buttons_serial.h"
#include "config.h"
#include "shared_state.h"

void inputTask(void* arg) {
  const uint8_t pins[3]    = { BTN_START, BTN_UP, BTN_DOWN };
  bool pressed[3]          = { false, false, false };
  uint8_t same[3]          = { 0, 0, 0 };
  unsigned long downAt[3]  = { 0, 0, 0 };
  unsigned long repeatAt[3]= { 0, 0, 0 };
  bool longDone            = false;
  bool longUsed[3]         = { false, false, false };
  float rpmAtPress         = DEFAULT_RPM;

  char line[16];
  uint8_t len = 0;

  for (;;) {
    unsigned long now = millis();

    // Scan physical push buttons with 30 ms debounce
    for (int i = 0; i < 3; i++) {
      bool raw = (digitalRead(pins[i]) == LOW);
      if (raw == pressed[i]) {
        same[i] = 0;
      } else if (++same[i] >= 3) {
        same[i] = 0;
        pressed[i] = raw;

        if (raw) {
          downAt[i] = now;
          repeatAt[i] = now;
          if (i == 0) longDone = false;
          if (i > 0) { longUsed[i] = false; rpmAtPress = setRpm; }
          if (i == 1) changeRpm(+RPM_STEP);
          if (i == 2) changeRpm(-RPM_STEP);
        } else if (i == 0 && !longDone) {
          command("toggle");
        }
      }

      if (pressed[i]) {
        // Hold START for 2 s to zero angle
        if (i == 0 && !longDone && now - downAt[0] >= 2000) {
          longDone = true;
          command("zero");
        }
        // Hold UP or DOWN for 2 s to start automated test modes
        if (i > 0 && !longUsed[i] && now - downAt[i] >= MODE_LONG_PRESS_MS) {
          longUsed[i] = true;
          if (!modeActive) setRpm = rpmAtPress;
          command(i == 1 ? "ip2100" : "ip2200");
        }
        // Hold UP or DOWN > 500 ms for continuous RPM adjustment
        if (i > 0 && !longUsed[i] && now - downAt[i] > 500 && now - repeatAt[i] > 150) {
          repeatAt[i] = now;
          changeRpm(i == 1 ? +RPM_STEP : -RPM_STEP);
        }
      }
    }

    // Parse Serial Monitor commands (115200 baud, Newline)
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') {
        line[len] = '\0';
        if (len > 0) {
          char f = line[0];
          if      (f == 's') command("stop");
          else if (f == 'g') command("start");
          else if (f == 'r') command("rev");
          else if (f == 'z') command("zero");
          else if (f == 'd') printInfo();
          else if (f == 'm') command(line[1] == '2' ? "ip2200" : "ip2100");
          else if (!modeActive && ((f >= '0' && f <= '9') || f == '-' || f == '.')) {
            float v = atof(line);
            if (v == 0) command("stop");
            else {
              setRpmValue(v);
              wantFwd = (v > 0);
              runEnabled = true;
            }
          }
        }
        len = 0;
      } else if (len < sizeof(line) - 1) {
        line[len++] = c;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
