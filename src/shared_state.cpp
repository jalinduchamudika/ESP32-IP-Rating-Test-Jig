#include "shared_state.h"
#include "config.h"
#include <WiFi.h>

volatile float    setRpm     = DEFAULT_RPM;
volatile bool     runEnabled = false;
volatile bool     wantFwd    = true;
volatile float    actualRpm  = 0.0f;
volatile uint32_t stepCount  = 0;

volatile uint32_t flowPulses = 0;
volatile uint32_t flowLastUs = 0;
volatile float    flowRate   = 0.0f;
volatile float    flowTotalL = 0.0f;
volatile bool     flowAlarm  = false;

volatile bool  imuOk            = false;
volatile bool  imuReadOk        = false;
volatile float rollShown        = 0.0f;
volatile float pitchShown       = 0.0f;
volatile float rollZero         = 0.0f;
volatile float pitchZero        = 0.0f;
volatile float axRaw            = 0.0f;
volatile float ayRaw            = 0.0f;
volatile float azRaw            = 0.0f;
volatile bool  zeroRequested    = false;
volatile bool  saveRpmRequested = false;

volatile unsigned long msgUntilMs = 0;
char msgText[24] = "";

volatile uint8_t  modeActive       = 0;
volatile uint8_t  modeStage        = 0;
volatile uint8_t  modePhase        = 0;
volatile unsigned long modePhaseStartMs = 0;
volatile uint32_t modeElapsedS     = 0;
volatile uint32_t modeTotalS       = 0;
volatile int      modePct          = 0;
volatile bool     modeCountdown    = false;
volatile float    modeSavedRpm     = DEFAULT_RPM;

volatile uint32_t moveSteps = 0;
volatile bool     moveBusy  = false;
volatile float    moveRpm   = 1.0f;

void changeRpm(float delta) {
  if (modeActive) return;
  float v = constrain((float)setRpm + delta, MIN_RPM, MAX_RPM);
  setRpm = roundf(v * 10.0f) / 10.0f;
}

void setRpmValue(float v) {
  if (modeActive) return;
  v = constrain(fabsf(v), MIN_RPM, MAX_RPM);
  setRpm = roundf(v * 10.0f) / 10.0f;
}

void setMessage(const char* t) {
  strncpy(msgText, t, sizeof(msgText) - 1);
  msgText[sizeof(msgText) - 1] = '\0';
  msgUntilMs = millis() + 2000;
}

void startMode(uint8_t m) {
  if (modeActive) return;
  modeSavedRpm = setRpm;
  modeStage = 0;
  modePhase = 0;
  modeElapsedS = 0;
  modeTotalS = 0;
  modePct = 0;
  moveBusy = false;
  moveSteps = 0;
  modePhaseStartMs = millis();

  if (m == 1) setRpm = MODE_IP2100_RPM;
  modeCountdown = (m == 1 && MODE_IP2100_COUNTDOWN_SECONDS > 0);
  if (modeCountdown) modeTotalS = MODE_IP2100_COUNTDOWN_SECONDS;

  runEnabled = true;
  modeActive = m;
  setMessage(m == 1 ? "IP2100 STARTED" : "IP2200 STARTED");
}

void endMode(bool finished) {
  modeActive = 0;
  modeCountdown = false;
  moveSteps = 0;
  moveBusy = false;
  runEnabled = false;
  setRpm = modeSavedRpm;
  setMessage(finished ? "MODE DONE" : "MODE STOPPED");
}

void modeTextBuf(char* out, size_t n) {
  if (modeActive == 1) {
    if (modeCountdown) {
      uint32_t left = (modeTotalS > modeElapsedS) ? (modeTotalS - modeElapsedS) : 0;
      snprintf(out, n, "Starting in %u s", (unsigned)left);
    } else {
      snprintf(out, n, "Running %.1f rpm", (float)MODE_IP2100_RPM);
    }
  } else if (modeActive == 2) {
    if (modePhase == 0) {
      snprintf(out, n, "HOLD %d deg (%d/%d)", (int)modeStage * IP2200_STEP_DEG, (int)modeStage + 1, IP2200_STAGE_COUNT);
    } else {
      snprintf(out, n, "MOVING to %d deg", ((int)modeStage + 1) * IP2200_STEP_DEG);
    }
  } else {
    out[0] = '\0';
  }
}

void command(const char* c) {
  if (!strcmp(c, "ip2100")) { startMode(1); return; }
  if (!strcmp(c, "ip2200")) { startMode(2); return; }

  if (modeActive) {
    if (!strcmp(c, "toggle") || !strcmp(c, "start") || !strcmp(c, "stop")) endMode(false);
    else if (!strcmp(c, "zero")) zeroRequested = true;
    return;
  }

  if      (!strcmp(c, "toggle"))   runEnabled = !runEnabled;
  else if (!strcmp(c, "start"))    runEnabled = true;
  else if (!strcmp(c, "stop"))     runEnabled = false;
  else if (!strcmp(c, "up"))       changeRpm(+RPM_STEP);
  else if (!strcmp(c, "down"))     changeRpm(-RPM_STEP);
  else if (!strcmp(c, "rev"))      wantFwd = !wantFwd;
  else if (!strcmp(c, "zero"))     zeroRequested = true;
  else if (!strcmp(c, "savedef"))  saveRpmRequested = true;
  else if (!strncmp(c, "rpm:", 4)) setRpmValue(atof(c + 4));
}

const char* stateText() {
  if (flowAlarm) return "FLOW ALERT";
  return runEnabled ? "RUNNING" : "PAUSED";
}

String currentIp() {
  if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
  return WiFi.softAPIP().toString();
}

void printInfo() {
  Serial.println(F("---- SYSTEM DIAGNOSTICS ----"));
  Serial.printf("State: %s | Target: %.1f rpm | Actual: %.2f rpm | Steps: %lu\n",
                stateText(), (float)setRpm, (float)actualRpm, (unsigned long)stepCount);
  Serial.printf("Pins: STEP=GPIO %d, DIR=GPIO %d (%d pulses/rev)\n", STEP_PIN, DIR_PIN, PULSES_PER_REV);
  Serial.printf("MPU6050 Raw: X=%.2f  Y=%.2f  Z=%.2f  (Status: %s)\n",
                (float)axRaw, (float)ayRaw, (float)azRaw,
                !imuOk ? "NOT FOUND" : (imuReadOk ? "OK" : "NO DATA"));
  Serial.printf("YF-S201 Flow: %.2f L/min | Cumulative: %.2f L\n", (float)flowRate, (float)flowTotalL);
  Serial.println(F("----------------------------"));
}
