#include "flow_sensor.h"
#include "config.h"
#include "shared_state.h"

void IRAM_ATTR flowISR() {
  uint32_t t = micros();
  if (t - flowLastUs >= FLOW_MIN_GAP_US) {
    flowPulses = flowPulses + 1;
    flowLastUs = t;
  }
}

void initFlowSensor() {
  pinMode(FLOW_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(FLOW_PIN), flowISR, FALLING);
}

void updateFlow() {
  noInterrupts();
  uint32_t p = flowPulses;
  flowPulses = 0;
  interrupts();

  if (p < FLOW_MIN_PULSES) p = 0;
  float lpm = p / FLOW_HZ_PER_LPM;
  flowRate = lpm;
  flowTotalL = flowTotalL + lpm / 60.0f;

  if (lpm > FLOW_ALARM_LPM) flowAlarm = true;
  else if (lpm < FLOW_ALARM_LPM * 0.95f) flowAlarm = false;
}
