#ifndef SHARED_STATE_H
#define SHARED_STATE_H

#include <Arduino.h>

// Motor status and targets
extern volatile float    setRpm;
extern volatile bool     runEnabled;
extern volatile bool     wantFwd;
extern volatile float    actualRpm;
extern volatile uint32_t stepCount;

// Flow sensor telemetry
extern volatile uint32_t flowPulses;
extern volatile uint32_t flowLastUs;
extern volatile float    flowRate;
extern volatile float    flowTotalL;
extern volatile bool     flowAlarm;

// IMU telemetry and calibration flags
extern volatile bool  imuOk;
extern volatile bool  imuReadOk;
extern volatile float rollShown;
extern volatile float pitchShown;
extern volatile float rollZero;
extern volatile float pitchZero;
extern volatile float axRaw;
extern volatile float ayRaw;
extern volatile float azRaw;
extern volatile bool  zeroRequested;
extern volatile bool  saveRpmRequested;

// On-screen status banner
extern volatile unsigned long msgUntilMs;
extern char msgText[24];

// Automated test mode state (0 = Manual, 1 = IP2100, 2 = IP2200)
extern volatile uint8_t  modeActive;
extern volatile uint8_t  modeStage;
extern volatile uint8_t  modePhase;
extern volatile unsigned long modePhaseStartMs;
extern volatile uint32_t modeElapsedS;
extern volatile uint32_t modeTotalS;
extern volatile int      modePct;
extern volatile bool     modeCountdown;
extern volatile float    modeSavedRpm;

// Inter-core positioning commands (Core 0 -> Core 1)
extern volatile uint32_t moveSteps;
extern volatile bool     moveBusy;
extern volatile float    moveRpm;

// Shared control functions
void changeRpm(float delta);
void setRpmValue(float v);
void setMessage(const char* t);
void startMode(uint8_t m);
void endMode(bool finished);
void modeTextBuf(char* out, size_t n);
void command(const char* c);
const char* stateText();
String currentIp();
void printInfo();

#endif
