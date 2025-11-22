#ifndef LED_CONTROL_H
#define LED_CONTROL_H

#include <Arduino.h>

namespace LEDControl {
    // Initialize the LED system
    void begin();
    
    // Set brightness directly (0-255)
    void setBrightness(int pwmValue);
    
    // Get current brightness (0-255)
    int getBrightness();
    
    // Increment brightness by 25 (discrete step)
    void incrementBrightness();
    
    // Decrement brightness by 25 (discrete step)
    void decrementBrightness();
    
    // Start smooth ramping up
    void startRampUp();
    
    // Start smooth ramping down
    void startRampDown();
    
    // Stop any ramping
    void stopRamp();
    
    // Play connection animation (blocks for 2 seconds)
    void playConnectionAnimation();
    
    // Update LED (call this in loop to handle smooth ramping)
    void update();
}

#endif