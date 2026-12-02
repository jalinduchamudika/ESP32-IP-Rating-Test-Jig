#ifndef BUTTONS_SERIAL_H
#define BUTTONS_SERIAL_H

// FreeRTOS task on Core 0 for debounced physical buttons and Serial Monitor commands
void inputTask(void* arg);

#endif
