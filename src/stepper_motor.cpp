#include "stepper_motor.h"
#include "config.h"
#include "shared_state.h"
#include "esp_timer.h"

void motorTask(void* arg) {
  disableCore1WDT();
  disableLoopWDT();

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, HIGH);

  float    rpm = 0.0f;
  bool     fwd = true;
  uint64_t intervalUs = 0, pulseUs = 10, nextStepUs = 0, pulseEndUs = 0;
  bool     pulseHigh = false;
  uint32_t moveTarget = 0;
  uint64_t lastRampUs = esp_timer_get_time();

  for (;;) {
    uint64_t now = esp_timer_get_time();

    // Update speed ramp every 5 ms
    if (now - lastRampUs >= 5000) {
      float dt = (now - lastRampUs) * 1e-6f;
      lastRampUs = now;

      float goal  = runEnabled ? (float)setRpm : 0.0f;
      bool  wantF = wantFwd;

      // In IP2200 mode or during IP2100 countdown, hold position unless a step turn is active
      if (modeActive == 2 || modeCountdown) goal = 0.0f;
      if (modeActive != 2) { moveBusy = false; moveSteps = 0; }

      if (moveSteps && !moveBusy) {
        moveTarget = stepCount + moveSteps;
        moveBusy = true;
        moveSteps = 0;
      }

      if (moveBusy) {
        int32_t left = (int32_t)(moveTarget - stepCount);
        if (left <= 0) {
          moveBusy = false;
          rpm = 0.0f;
          goal = 0.0f;
        } else {
          goal = moveRpm;
          float decelSteps = ((rpm + START_RPM) * 0.5f * PULSES_PER_REV / 60.0f) * ((rpm - START_RPM) / ACCEL_RPM_PER_S);
          if (rpm > START_RPM && left <= decelSteps) goal = START_RPM;
        }
      }

      // Decelerate to zero before reversing direction
      if (rpm > 0.0f && goal > 0.0f && wantF != fwd) goal = 0.0f;

      if (rpm == 0.0f) {
        if (wantF != fwd && !pulseHigh) {
          fwd = wantF;
          digitalWrite(DIR_PIN, fwd ? HIGH : LOW);
          delayMicroseconds(100);
        }
        if (goal > 0.0f) {
          rpm = min(START_RPM, goal);
          nextStepUs = esp_timer_get_time() + 100;
        }
      } else {
        float d = ACCEL_RPM_PER_S * dt;
        if (rpm < goal)      rpm = min(rpm + d, goal);
        else if (rpm > goal) rpm = max(rpm - d, goal);
        if (goal == 0.0f && rpm <= START_RPM) rpm = 0.0f;
      }

      if (rpm > 0.0f) {
        intervalUs = (uint64_t)(60000000.0 / (rpm * PULSES_PER_REV));
        pulseUs = intervalUs / 2;
        if (pulseUs < 10)   pulseUs = 10;
        if (pulseUs > 1000) pulseUs = 1000;
      }
      actualRpm = rpm;
    }

    // Generate STEP pulse edges
    now = esp_timer_get_time();
    if (pulseHigh) {
      if (now >= pulseEndUs) {
        digitalWrite(STEP_PIN, LOW);
        pulseHigh = false;
      }
    } else if (rpm > 0.0f) {
      if (now >= nextStepUs && !(moveBusy && (int32_t)(moveTarget - stepCount) <= 0)) {
        digitalWrite(STEP_PIN, HIGH);
        pulseHigh = true;
        pulseEndUs = now + pulseUs;
        stepCount = stepCount + 1;
        nextStepUs += intervalUs;
        if (nextStepUs + intervalUs < now) nextStepUs = now + intervalUs;
      }
    } else {
      vTaskDelay(1);
    }
  }
}

void modeTask(void* arg) {
  const uint32_t stepsPerMove = (uint32_t)(((uint64_t)PULSES_PER_REV * IP2200_STEP_DEG) / 360);
  uint32_t moveStartCount = 0;

  for (;;) {
    unsigned long now = millis();

    if (modeActive == 1 && modeCountdown) {
      unsigned long el   = now - modePhaseStartMs;
      unsigned long cdMs = (unsigned long)MODE_IP2100_COUNTDOWN_SECONDS * 1000UL;
      modeTotalS   = MODE_IP2100_COUNTDOWN_SECONDS;
      modeElapsedS = (el >= cdMs) ? MODE_IP2100_COUNTDOWN_SECONDS : (uint32_t)(el / 1000UL);
      modePct      = (el >= cdMs) ? 100 : (int)(el * 100UL / cdMs);

      if (el >= cdMs) {
        modeTotalS = MODE_IP2100_SECONDS;
        modeElapsedS = 0;
        modePct = 0;
        modePhaseStartMs = millis();
        modeCountdown = false;
      }
    }
    else if (modeActive == 1) {
      unsigned long el      = now - modePhaseStartMs;
      unsigned long totalMs = (unsigned long)MODE_IP2100_SECONDS * 1000UL;
      modeTotalS   = MODE_IP2100_SECONDS;
      modeElapsedS = (el >= totalMs) ? MODE_IP2100_SECONDS : (uint32_t)(el / 1000UL);
      modePct      = (el >= totalMs) ? 100 : (int)(el * 100UL / totalMs);

      if (el >= totalMs) endMode(true);
    }
    else if (modeActive == 2) {
      if (modePhase == 0) {
        unsigned long el     = now - modePhaseStartMs;
        unsigned long holdMs = (unsigned long)IP2200_HOLD_SECONDS * 1000UL;
        modeTotalS   = IP2200_HOLD_SECONDS;
        modeElapsedS = (el >= holdMs) ? IP2200_HOLD_SECONDS : (uint32_t)(el / 1000UL);
        modePct      = (el >= holdMs) ? 100 : (int)(el * 100UL / holdMs);

        if (el >= holdMs) {
          if (modeStage >= IP2200_STAGE_COUNT - 1) {
            endMode(true);
          } else {
            modeTotalS = 0;
            modeElapsedS = 0;
            modePct = 0;
            moveStartCount = stepCount;
            moveRpm = IP2200_MOVE_RPM;
            modePhase = 1;
            moveSteps = stepsPerMove;
          }
        }
      } else {
        uint32_t done = stepCount - moveStartCount;
        modePct = (done >= stepsPerMove) ? 100 : (int)(((uint64_t)done * 100) / stepsPerMove);

        if (!moveBusy && moveSteps == 0) {
          modeStage = modeStage + 1;
          modePhase = 0;
          modePhaseStartMs = millis();
          modePct = 0;
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}
