#include "oled_display.h"
#include "config.h"
#include "shared_state.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

static Adafruit_SH1107 display(128, 128, &Wire, -1);

void initDisplay() {
  display.begin(0x3C, true);
  Wire.setClock(400000);
  display.setContrast(0x2F);

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.drawRoundRect(1, 1, 126, 126, 10, SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(64 - (int)strlen(JIG_LINE1) * 6, 40);
  display.print(JIG_LINE1);
  display.setCursor(64 - (int)strlen(JIG_LINE2) * 6, 62);
  display.print(JIG_LINE2);
  display.setTextSize(1);
  display.setCursor(34, 96);
  display.print(F("Starting..."));
  display.display();
}

static void drawModeScreen() {
  unsigned long now = millis();
  uint32_t el = modeElapsedS, tot = modeTotalS;
  char mt[48];
  char tb[32];
  modeTextBuf(mt, sizeof(mt));

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(modeActive == 1 ? F("IP2100") : F("IP2200"));
  display.setTextSize(1);
  display.setCursor(84, 4);
  display.print(F("MODE ON"));
  display.drawLine(0, 18, 127, 18, SH110X_WHITE);

  display.setCursor(0, 22);
  display.print(mt);

  if (modeCountdown) {
    uint32_t cd = (tot > el) ? (tot - el) : 0;
    display.setTextSize(3);
    display.setCursor(0, 36);
    display.print((unsigned)cd);
    display.print(F(" s"));
    display.setTextSize(1);
  } else {
    display.setCursor(0, 34);
    display.print(F("Motor "));
    display.print((float)actualRpm, 1);
    display.print(F(" rpm"));

    display.setCursor(0, 46);
    if (tot) {
      snprintf(tb, sizeof(tb), "Time %02u:%02u / %02u:%02u",
               (unsigned)(el / 60), (unsigned)(el % 60),
               (unsigned)(tot / 60), (unsigned)(tot % 60));
      display.print(tb);
      uint32_t left = (tot > el) ? (tot - el) : 0;
      snprintf(tb, sizeof(tb), "Left %02u:%02u", (unsigned)(left / 60), (unsigned)(left % 60));
      display.setCursor(0, 58);
      display.print(tb);
    } else {
      display.print(F("Turning..."));
    }
  }

  display.drawRect(0, 72, 128, 12, SH110X_WHITE);
  display.fillRect(2, 74, (124 * (int)modePct) / 100, 8, SH110X_WHITE);

  display.setCursor(0, 90);
  if (flowAlarm && (now / 400) % 2 == 0) {
    display.print(F("FLOW HIGH! ADJUST"));
  } else {
    display.print(F("Flow "));
    display.print((float)flowRate, 2);
    display.print(F(" L/min"));
  }

  display.setCursor(0, 102);
  if (imuOk && imuReadOk) {
    display.print(F("Roll:"));
    display.print((float)rollShown, ANGLE_DECIMALS);
    display.print(F(" Pitch:"));
    display.print((float)pitchShown, ANGLE_DECIMALS);
  } else {
    display.print(F("IMU: no data"));
  }

  display.setCursor(0, 116);
  display.print(F("START button = stop"));
  display.display();
}

void drawDashboard() {
  unsigned long now = millis();
  if (modeActive) {
    drawModeScreen();
    return;
  }

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print(JIG_LINE1);
  display.print(' ');
  display.print(JIG_LINE2);
  display.drawLine(0, 9, 127, 9, SH110X_WHITE);

  if (flowAlarm) {
    if ((now / 400) % 2 == 0) {
      display.fillRect(0, 11, 128, 11, SH110X_WHITE);
      display.setTextColor(SH110X_BLACK);
    }
    display.setCursor(4, 13);
    display.print(F("FLOW HIGH! ADJUST"));
    display.setTextColor(SH110X_WHITE);
  } else {
    display.drawRect(0, 11, 128, 11, SH110X_WHITE);
    display.setCursor(4, 13);
    display.print(stateText());
  }

  display.setTextSize(2);
  display.setCursor(0, 26);
  display.print((float)actualRpm, 1);
  display.print(F(" RPM"));

  display.setTextSize(1);
  display.setCursor(0, 46);
  display.print(F("Set "));
  display.print((float)setRpm, 1);
  display.print(F(" rpm  "));
  display.print(wantFwd ? F("CW") : F("CCW"));

  display.setCursor(0, 58);
  if (!imuOk)          display.print(F("IMU: not found"));
  else if (!imuReadOk) display.print(F("IMU: no data"));
  else {
    display.print(F("Roll:"));
    display.print((float)rollShown, ANGLE_DECIMALS);
    display.print(F(" Pitch:"));
    display.print((float)pitchShown, ANGLE_DECIMALS);
  }

  display.setCursor(0, 70);
  display.print(F("Flow:  "));
  display.print((float)flowRate, 2);
  display.print(F(" L/min"));

  display.setCursor(0, 82);
  display.print(F("Total: "));
  display.print((float)flowTotalL, 2);
  display.print(F(" L"));

  display.setCursor(0, 94);
  display.print(F("Steps: "));
  display.print((uint32_t)stepCount);

  display.setCursor(0, 106);
  display.print(currentIp());

  if (now < msgUntilMs) {
    display.fillRect(0, 117, 128, 11, SH110X_WHITE);
    display.setTextColor(SH110X_BLACK);
    display.setCursor(4, 119);
    display.print(msgText);
  }
  display.display();
}
