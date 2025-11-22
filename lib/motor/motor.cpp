#include <Arduino.h>
#include "button_state.h"
#include "led_control.h"
#include "motor_control.h"  // ADD THIS

// Track if we've played the connection animation
static bool connectionAnimationPlayed = false;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    LEDControl::begin();
    ButtonState::begin();
    MotorControl::begin();  // ADD THIS
}

void loop() {
    // Update all systems
    ButtonState::update();
    LEDControl::update();
    MotorControl::update();  // ADD THIS
    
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
    
    // ========== LED CONTROL (A/Y buttons) ==========
    // Get current button states
    ButtonState::State currA = ButtonState::getA();
    ButtonState::State currY = ButtonState::getY();
    
    // Check if both buttons are active (pressed or held)
    bool aActive = (currA == ButtonState::PRESSED || currA == ButtonState::HELD);
    bool yActive = (currY == ButtonState::PRESSED || currY == ButtonState::HELD);
    
    // Do nothing if both buttons are active simultaneously
    if (aActive && yActive) {
        LEDControl::stopRamp();
    } else {
        // Track previous states to detect transitions
        static ButtonState::State lastA = ButtonState::OFF;
        static ButtonState::State lastY = ButtonState::OFF;
        
        // Handle A button (brightness up)
        if (currA == ButtonState::PRESSED && lastA == ButtonState::OFF) {
            LEDControl::incrementBrightness();
        } 
        else if (currA == ButtonState::HELD && lastA == ButtonState::PRESSED) {
            LEDControl::startRampUp();
        }
        else if (currA == ButtonState::OFF && lastA != ButtonState::OFF) {
            LEDControl::stopRamp();
        }
        
        // Handle Y button (brightness down)
        if (currY == ButtonState::PRESSED && lastY == ButtonState::OFF) {
            LEDControl::decrementBrightness();
        } 
        else if (currY == ButtonState::HELD && lastY == ButtonState::PRESSED) {
            LEDControl::startRampDown();
        }
        else if (currY == ButtonState::OFF && lastY != ButtonState::OFF) {
            LEDControl::stopRamp();
        }
        
        // Update previous states
        lastA = currA;
        lastY = currY;
    }
    
    // ========== MOTOR CONTROL (Stick directions) ==========
    ButtonState::State currUp = ButtonState::getStickUp();
    ButtonState::State currDown = ButtonState::getStickDown();
    ButtonState::State currLeft = ButtonState::getStickLeft();
    ButtonState::State currRight = ButtonState::getStickRight();
    
    // Motor 1 control (Up/Down)
    bool upActive = (currUp == ButtonState::PRESSED || currUp == ButtonState::HELD);
    bool downActive = (currDown == ButtonState::PRESSED || currDown == ButtonState::HELD);
    
    if (upActive && downActive) {
        // Both pressed - stop motor
        MotorControl::stopMotor1();
    } else if (upActive) {
        // Up pressed/held - clockwise
        MotorControl::startMotor1Clockwise();
    } else if (downActive) {
        // Down pressed/held - counter-clockwise
        MotorControl::startMotor1CounterClockwise();
    } else {
        // Neither pressed - stop motor
        MotorControl::stopMotor1();
    }
    
    // Motor 2 control (Left/Right)
    bool leftActive = (currLeft == ButtonState::PRESSED || currLeft == ButtonState::HELD);
    bool rightActive = (currRight == ButtonState::PRESSED || currRight == ButtonState::HELD);
    
    if (leftActive && rightActive) {
        // Both pressed - stop motor
        MotorControl::stopMotor2();
    } else if (rightActive) {
        // Right pressed/held - clockwise
        MotorControl::startMotor2Clockwise();
    } else if (leftActive) {
        // Left pressed/held - counter-clockwise
        MotorControl::startMotor2CounterClockwise();
    } else {
        // Neither pressed - stop motor
        MotorControl::stopMotor2();
    }
    
    delay(10);
}