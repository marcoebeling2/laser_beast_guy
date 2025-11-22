#include "led_control.h"

namespace LEDControl {

// LED Configuration
const int LED_PIN = 25;
const int PWM_CHANNEL = 0;
const int PWM_FREQ = 5000;
const int PWM_RESOLUTION = 8;

// Brightness state
static int currentBrightness = 127;  // Start at 50% (127/255)

// Ramping state
enum RampMode {
    NONE,
    RAMP_UP,
    RAMP_DOWN
};

static RampMode rampMode = NONE;
static uint32_t lastRampUpdate = 0;
const uint32_t RAMP_UPDATE_INTERVAL = 10;  // Update every 10ms for smooth ramping
const int RAMP_STEP = 2;  // Increment/decrement by 2 per update (adjustable for speed)

void begin() {
    ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
    ledcAttachPin(LED_PIN, PWM_CHANNEL);
    setBrightness(127);  // Set to 50% on boot
    Serial.println("LED Control initialized at 50% brightness");
}

void setBrightness(int pwmValue) {
    // Clamp to valid range
    if (pwmValue < 0) pwmValue = 0;
    if (pwmValue > 255) pwmValue = 255;
    
    currentBrightness = pwmValue;
    ledcWrite(PWM_CHANNEL, currentBrightness);
}

int getBrightness() {
    return currentBrightness;
}

void incrementBrightness() {
    int newBrightness = currentBrightness + 25;
    if (newBrightness > 255) newBrightness = 255;
    setBrightness(newBrightness);
    Serial.printf("LED Brightness: %d/255\n", currentBrightness);
}

void decrementBrightness() {
    int newBrightness = currentBrightness - 25;
    if (newBrightness < 0) newBrightness = 0;
    setBrightness(newBrightness);
    Serial.printf("LED Brightness: %d/255\n", currentBrightness);
}

void startRampUp() {
    rampMode = RAMP_UP;
    lastRampUpdate = millis();
}

void startRampDown() {
    rampMode = RAMP_DOWN;
    lastRampUpdate = millis();
}

void stopRamp() {
    if (rampMode != NONE) {
        Serial.printf("LED Brightness: %d/255\n", currentBrightness);
    }
    rampMode = NONE;
}

void playConnectionAnimation() {
    Serial.println("Playing connection animation...");
    
    // Remember the brightness before animation
    int savedBrightness = currentBrightness;
    
    // Blink 2 times over 2 seconds (1s per cycle = 0.5s on, 0.5s off)
    for (int i = 0; i < 2; i++) {
        setBrightness(127);  // 50% on
        delay(500);
        setBrightness(0);    // Off
        delay(500);
    }
    
    // Restore previous brightness
    setBrightness(savedBrightness);
    Serial.println("Connection animation complete");
}

void update() {
    if (rampMode == NONE) {
        return;
    }
    
    uint32_t now = millis();
    if (now - lastRampUpdate >= RAMP_UPDATE_INTERVAL) {
        lastRampUpdate = now;
        
        if (rampMode == RAMP_UP) {
            int newBrightness = currentBrightness + RAMP_STEP;
            if (newBrightness > 255) {
                newBrightness = 255;
                stopRamp();  // Stop when we hit max
            }
            setBrightness(newBrightness);
        } 
        else if (rampMode == RAMP_DOWN) {
            int newBrightness = currentBrightness - RAMP_STEP;
            if (newBrightness < 0) {
                newBrightness = 0;
                stopRamp();  // Stop when we hit min
            }
            setBrightness(newBrightness);
        }
    }
}

} // namespace LEDControl