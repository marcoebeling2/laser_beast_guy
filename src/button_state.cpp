#include "button_state.h"
#include <Arduino.h>
#include <Bluepad32.h>

namespace ButtonState {

// Hold threshold in milliseconds
const uint32_t HOLD_THRESHOLD = 500;  // 0.5 seconds
const int STICK_THRESHOLD = 200;

// Internal gamepad pointer
static GamepadPtr gp;

// Struct to track button timing
struct ButtonTracker {
    bool isDown;
    uint32_t pressStartTime;
    State state;
    
    ButtonTracker() : isDown(false), pressStartTime(0), state(OFF) {}
};

// Track buttons that can be held (A, Y, and stick directions)
static ButtonTracker btnA, btnY;
static ButtonTracker stickUp, stickDown, stickLeft, stickRight;

// Track simple on/off buttons
static bool btnB = false, btnX = false;
static bool btnL = false, btnR = false;
static bool btnStart = false, btnSelect = false;

// Connection callbacks
static void onConnectedGamepad(GamepadPtr g) {
    gp = g;
    Serial.printf("\n=== Gamepad Connected: %s ===\n", g->getModelName());
}

static void onDisconnectedGamepad(GamepadPtr g) {
    if (gp == g) {
        gp = nullptr;
        Serial.println("\n=== Gamepad Disconnected ===");
    }
}

// Update individual button state
static void updateButtonState(ButtonTracker& btn, bool isPressed) {
    uint32_t now = millis();
    
    if (isPressed) {
        if (!btn.isDown) {
            // Just pressed
            btn.isDown = true;
            btn.pressStartTime = now;
            btn.state = PRESSED;
        } else {
            // Already down - check if held
            if ((now - btn.pressStartTime) >= HOLD_THRESHOLD) {
                btn.state = HELD;
            }
        }
    } else {
        // Released
        btn.isDown = false;
        btn.state = OFF;
    }
}

// Public functions
void begin() {
    BP32.setup(&onConnectedGamepad, &onDisconnectedGamepad);
    Serial.println("\n=== 8BitDo Zero 2 Button State Machine ===");
    Serial.println("Pairing: Hold B+START (1 blink), then hold SELECT for 3s");
    Serial.println("\nButtons with HOLD detection: A, Y, Stick directions");
    Serial.println("Simple ON/OFF buttons: B, X, L, R, Start, Select\n");
}

void update() {
    BP32.update();
    
    if (!isConnected()) {
        return;
    }
    
    // Read current button states (Nintendo layout mapping)
    bool currA = gp->b();  // Physical A is on the right (East)
    bool currB = gp->a();  // Physical B is on the bottom (South)
    bool currX = gp->y();  // Physical X is on the top (North)
    bool currY = gp->x();  // Physical Y is on the left (West)
    bool currL = gp->l1();
    bool currR = gp->r1();
    bool currStart = gp->miscStart();
    bool currSelect = gp->miscSelect();
    
    // Read stick position
    int lx = gp->axisX();
    int ly = gp->axisY();
    bool currUp = (ly < -STICK_THRESHOLD);
    bool currDown = (ly > STICK_THRESHOLD);
    bool currLeft = (lx < -STICK_THRESHOLD);
    bool currRight = (lx > STICK_THRESHOLD);
    
    // Update buttons with hold detection
    updateButtonState(btnA, currA);
    updateButtonState(btnY, currY);
    updateButtonState(stickUp, currUp);
    updateButtonState(stickDown, currDown);
    updateButtonState(stickLeft, currLeft);
    updateButtonState(stickRight, currRight);
    
    // Update simple buttons
    btnB = currB;
    btnX = currX;
    btnL = currL;
    btnR = currR;
    btnStart = currStart;
    btnSelect = currSelect;
}

bool isConnected() {
    return gp && gp->isConnected();
}

// Getters for buttons with hold detection
State getA() { return btnA.state; }
State getY() { return btnY.state; }
State getStickUp() { return stickUp.state; }
State getStickDown() { return stickDown.state; }
State getStickLeft() { return stickLeft.state; }
State getStickRight() { return stickRight.state; }

// Getters for simple buttons
bool getB() { return btnB; }
bool getX() { return btnX; }
bool getL() { return btnL; }
bool getR() { return btnR; }
bool getStart() { return btnStart; }
bool getSelect() { return btnSelect; }

const char* stateToString(State state) {
    switch(state) {
        case OFF: return "OFF";
        case PRESSED: return "PRESSED";
        case HELD: return "HELD";
        default: return "UNKNOWN";
    }
}

} // namespace ButtonState