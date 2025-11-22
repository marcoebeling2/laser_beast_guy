#include <Arduino.h>
#include "button_state.h"
#include "led_control.h"

// Track if we've played the connection animation
static bool connectionAnimationPlayed = false;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    LEDControl::begin();  // Initialize LED first (sets to 50%)
    ButtonState::begin();
}

void loop() {
    // Update button states
    ButtonState::update();
    
    // Update LED (handles smooth ramping)
    LEDControl::update();
    
    // Check for new connection and play animation once
    if (ButtonState::isConnected() && !connectionAnimationPlayed) {
        LEDControl::playConnectionAnimation();
        connectionAnimationPlayed = true;
    }
    
    // Reset animation flag if disconnected
    if (!ButtonState::isConnected()) {
        connectionAnimationPlayed = false;
        delay(100);
        return;
    }
    
    // Get current button states
    ButtonState::State currA = ButtonState::getA();
    ButtonState::State currY = ButtonState::getY();
    
    // Check if both buttons are active (pressed or held)
    bool aActive = (currA == ButtonState::PRESSED || currA == ButtonState::HELD);
    bool yActive = (currY == ButtonState::PRESSED || currY == ButtonState::HELD);
    
    // Do nothing if both buttons are active simultaneously
    if (aActive && yActive) {
        LEDControl::stopRamp();
        delay(10);
        return;
    }
    
    // Track previous states to detect transitions
    static ButtonState::State lastA = ButtonState::OFF;
    static ButtonState::State lastY = ButtonState::OFF;
    
    // Handle A button (brightness up)
    if (currA == ButtonState::PRESSED && lastA == ButtonState::OFF) {
        // Just pressed - increment by 25
        LEDControl::incrementBrightness();
    } 
    else if (currA == ButtonState::HELD && lastA == ButtonState::PRESSED) {
        // Just transitioned to HELD - start smooth ramp up
        LEDControl::startRampUp();
    }
    else if (currA == ButtonState::OFF && lastA != ButtonState::OFF) {
        // Button released - stop ramping
        LEDControl::stopRamp();
    }
    
    // Handle Y button (brightness down)
    if (currY == ButtonState::PRESSED && lastY == ButtonState::OFF) {
        // Just pressed - decrement by 25
        LEDControl::decrementBrightness();
    } 
    else if (currY == ButtonState::HELD && lastY == ButtonState::PRESSED) {
        // Just transitioned to HELD - start smooth ramp down
        LEDControl::startRampDown();
    }
    else if (currY == ButtonState::OFF && lastY != ButtonState::OFF) {
        // Button released - stop ramping
        LEDControl::stopRamp();
    }
    
    // Update previous states
    lastA = currA;
    lastY = currY;
    
    delay(10);
}