#pragma once
#include <stdint.h>

namespace ButtonState {

// Button state enum
enum State {
    OFF,
    PRESSED,
    HELD
};

// Initialize the button state system
void begin();

// Update all button states (call every loop)
void update();

// Check if gamepad is connected
bool isConnected();

// Get state for buttons with hold detection (A, Y, stick directions)
State getA();
State getY();
State getStickUp();
State getStickDown();
State getStickLeft();
State getStickRight();

// Get state for simple on/off buttons (B, X, L, R, Start, Select)
bool getB();
bool getX();
bool getL();
bool getR();
bool getStart();
bool getSelect();

// Helper function to convert state to string
const char* stateToString(State state);

} // namespace ButtonState