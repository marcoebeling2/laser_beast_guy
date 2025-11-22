#include <Arduino.h>
#include "button_state.h"
#include "led_control.h"
#include "motor_control.h"

// Track if we've played the connection animation
static bool connectionAnimationPlayed = false;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    LEDControl::begin();
    ButtonState::begin();
    MotorControl::begin();
}

void loop() {
    // Update all systems
    ButtonState::update();
    LEDControl::update();
    MotorControl::update();
    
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
    ButtonState::State currA = ButtonState::getA();
    ButtonState::State currY = ButtonState::getY();
    
    bool aActive = (currA == ButtonState::PRESSED || currA == ButtonState::HELD);
    bool yActive = (currY == ButtonState::PRESSED || currY == ButtonState::HELD);
    
    if (aActive && yActive) {
        LEDControl::stopRamp();
    } else {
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
        
        lastA = currA;
        lastY = currY;
    }
    
    // ========== MOTOR SPEED CONTROL (B/X buttons) ==========
    // B and X need PRESSED/HELD detection, so we need state tracking
    // Add B and X to your button_state.h/.cpp with hold detection
    // OR handle them here with simple boolean detection:
    
    static bool lastB = false;
    static bool lastX = false;
    static uint32_t bPressTime = 0;
    static uint32_t xPressTime = 0;
    const uint32_t HOLD_THRESHOLD = 500;
    
    bool currB = ButtonState::getB();
    bool currX = ButtonState::getX();
    uint32_t now = millis();
    
    // Handle B button (speed up / faster)
    if (currB && !lastB) {
        // Just pressed
        MotorControl::incrementSpeed();
        bPressTime = now;
    } else if (currB && lastB) {
        // Still pressed - check if held
        if ((now - bPressTime) >= HOLD_THRESHOLD) {
            MotorControl::startSpeedRampUp();
        }
    } else if (!currB && lastB) {
        // Released
        MotorControl::stopSpeedRamp();
    }
    
    // Handle X button (speed down / slower)
    if (currX && !lastX) {
        // Just pressed
        MotorControl::decrementSpeed();
        xPressTime = now;
    } else if (currX && lastX) {
        // Still pressed - check if held
        if ((now - xPressTime) >= HOLD_THRESHOLD) {
            MotorControl::startSpeedRampDown();
        }
    } else if (!currX && lastX) {
        // Released
        MotorControl::stopSpeedRamp();
    }
    
    lastB = currB;
    lastX = currX;
    
    // ========== MOTOR ENABLE/DISABLE (Start/Select) ==========
    static bool lastStart = false;
    static bool lastSelect = false;
    
    bool currStart = ButtonState::getStart();
    bool currSelect = ButtonState::getSelect();
    
    // Start button - enable motors
    if (currStart && !lastStart) {
        MotorControl::enableMotors();
    }
    
    // Select button - disable motors
    if (currSelect && !lastSelect) {
        MotorControl::disableMotors();
    }
    
    lastStart = currStart;
    lastSelect = currSelect;
    
    // ========== MOTOR DIRECTION CONTROL (Stick directions) ==========
    ButtonState::State currUp = ButtonState::getStickUp();
    ButtonState::State currDown = ButtonState::getStickDown();
    ButtonState::State currLeft = ButtonState::getStickLeft();
    ButtonState::State currRight = ButtonState::getStickRight();
    
    // Motor 1 control (Up/Down)
    bool upActive = (currUp == ButtonState::PRESSED || currUp == ButtonState::HELD);
    bool downActive = (currDown == ButtonState::PRESSED || currDown == ButtonState::HELD);
    
    if (upActive && downActive) {
        MotorControl::stopMotor1();
    } else if (upActive) {
        MotorControl::startMotor1Clockwise();
    } else if (downActive) {
        MotorControl::startMotor1CounterClockwise();
    } else {
        MotorControl::stopMotor1();
    }
    
    // Motor 2 control (Left/Right)
    bool leftActive = (currLeft == ButtonState::PRESSED || currLeft == ButtonState::HELD);
    bool rightActive = (currRight == ButtonState::PRESSED || currRight == ButtonState::HELD);
    
    if (leftActive && rightActive) {
        MotorControl::stopMotor2();
    } else if (rightActive) {
        MotorControl::startMotor2Clockwise();
    } else if (leftActive) {
        MotorControl::startMotor2CounterClockwise();
    } else {
        MotorControl::stopMotor2();
    }
    
    delay(10);
}