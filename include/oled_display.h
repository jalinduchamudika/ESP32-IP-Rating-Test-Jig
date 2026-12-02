#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

// Initialize SH1107 128x128 I2C OLED display and show startup splash screen
void initDisplay();

// Render either the active test-mode progress screen or the main live telemetry dashboard
void drawDashboard();

#endif
