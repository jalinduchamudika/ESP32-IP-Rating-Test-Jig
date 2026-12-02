#ifndef FLOW_SENSOR_H
#define FLOW_SENSOR_H

#include <Arduino.h>

// YF-S201 pulse counter
extern volatile uint32_t flowPulses;

// Configure GPIO interrupt
void initFlowSensor();

// Compute flow rate, cumulative volume and alarm state
void updateFlow();

// Interrupt service routine
void IRAM_ATTR flowISR();

#endif