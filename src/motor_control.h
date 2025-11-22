#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <Arduino.h>

namespace MotorControl {
    // Initialize the motor control system
    void begin();
    
    // Motor 1 control (Up/Down buttons)
    void startMotor1Clockwise();
    void startMotor1CounterClockwise();
    void stopMotor1();
    
    // Motor 2 control (Left/Right buttons)
    void startMotor2Clockwise();
    void startMotor2CounterClockwise();
    void stopMotor2();
    
    // Speed control (B/X buttons)
    void incrementSpeed();      // Make faster (B button)
    void decrementSpeed();      // Make slower (X button)
    void startSpeedRampUp();    // Smooth ramp up when held
    void startSpeedRampDown();  // Smooth ramp down when held
    void stopSpeedRamp();       // Stop ramping
    
    // Enable/Disable motors (Start/Select buttons)
    void enableMotors();        // Start button - turn on
    void disableMotors();       // Select button - turn off
    bool areMotorsEnabled();    // Check if motors are enabled
    
    // Update motor movements (call in loop)
    void update();
    
    // Get current motor states (for debugging)
    bool isMotor1Running();
    bool isMotor2Running();
    int getCurrentSpeed();      // Get current speed value
}

#endif