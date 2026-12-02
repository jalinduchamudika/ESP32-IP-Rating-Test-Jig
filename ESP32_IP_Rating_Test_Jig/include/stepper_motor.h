#ifndef STEPPER_MOTOR_H
#define STEPPER_MOTOR_H

// Dedicated FreeRTOS task pinned to ESP32 Core 1 for jitter-free pulse generation
void motorTask(void* arg);

// FreeRTOS task on Core 0 that sequences automated IP2100 and IP2200 test cycles
void modeTask(void* arg);

#endif
