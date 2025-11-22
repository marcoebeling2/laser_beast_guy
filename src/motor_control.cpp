#include "motor_control.h"
#include <TMCStepper.h>
#include <SPI.h>

namespace MotorControl {

// ========== Pin Definitions ==========
const int MOSI_PIN = 23;
const int MISO_PIN = 19;
const int SCK_PIN = 18;
const int EN_PIN = 21;

// Motor 1 pins
const int CS_PIN_1 = 16;
const int DIR_PIN_1 = 14;
const int STEP_PIN_1 = 13;

// Motor 2 pins
const int CS_PIN_2 = 17;
const int DIR_PIN_2 = 27;
const int STEP_PIN_2 = 26;

// Motor configuration
const float R_SENSE = 0.11f;
const int MOTOR_CURRENT = 840;  // mA
const int MICROSTEPS = 16;

// Speed configuration (microseconds between steps)
// Lower value = faster speed
const int SPEED_MIN = 200;      // Fastest (200µs between steps)
const int SPEED_MAX = 3000;     // Slowest (3000µs between steps)
const int SPEED_DEFAULT = 1000; // Default speed
const int SPEED_STEP = 100;     // Discrete step change (B/X press)

static int currentSpeed = SPEED_DEFAULT;
static bool motorsEnabled = false;  // Start with motors disabled

// Create driver objects
static TMC2130Stepper driver1(CS_PIN_1, R_SENSE, MOSI_PIN, MISO_PIN, SCK_PIN);
static TMC2130Stepper driver2(CS_PIN_2, R_SENSE, MOSI_PIN, MISO_PIN, SCK_PIN);

// Motor state tracking
enum MotorState {
    STOPPED,
    RUNNING_CW,
    RUNNING_CCW
};

static MotorState motor1State = STOPPED;
static MotorState motor2State = STOPPED;

// Timing for non-blocking stepping
static uint32_t lastStep1 = 0;
static uint32_t lastStep2 = 0;

// Speed ramping state
enum SpeedRampMode {
    RAMP_NONE,
    RAMP_SPEED_UP,
    RAMP_SPEED_DOWN
};

static SpeedRampMode speedRampMode = RAMP_NONE;
static uint32_t lastSpeedUpdate = 0;
const uint32_t SPEED_RAMP_INTERVAL = 50;  // Update every 50ms
const int SPEED_RAMP_STEP = 20;           // Ramp by 20µs per update

// ========== Helper Functions ==========

void configureDriver(TMC2130Stepper &driver, const char* name) {
    driver.begin();
    driver.toff(4);
    driver.rms_current(MOTOR_CURRENT);
    driver.microsteps(MICROSTEPS);
    driver.pwm_autoscale(true);
    driver.en_pwm_mode(true);
    
    // Disable false error diagnostics
    driver.diag0_error(0);
    driver.diag0_otpw(0);
    driver.diag1_stall(0);
    
    Serial.printf("  %s configured: %dmA, %dx microstepping\n", 
                  name, MOTOR_CURRENT, MICROSTEPS);
}

void stepMotor1() {
    digitalWrite(STEP_PIN_1, HIGH);
    delayMicroseconds(2);
    digitalWrite(STEP_PIN_1, LOW);
}

void stepMotor2() {
    digitalWrite(STEP_PIN_2, HIGH);
    delayMicroseconds(2);
    digitalWrite(STEP_PIN_2, LOW);
}

void printSpeedInfo() {
    // Calculate approximate RPM for reference
    // steps_per_sec = 1,000,000 / currentSpeed
    // rotations_per_sec = steps_per_sec / (200 * MICROSTEPS)
    // RPM = rotations_per_sec * 60
    float stepsPerSec = 1000000.0 / currentSpeed;
    float rpm = (stepsPerSec / (200.0 * MICROSTEPS)) * 60.0;
    
    Serial.printf("Motor Speed: %dµs between steps (~%.1f RPM)\n", currentSpeed, rpm);
}

// ========== Public Functions ==========

void begin() {
    Serial.println("\n=== Motor Control Initialization ===");
    
    // Setup pins
    pinMode(EN_PIN, OUTPUT);
    pinMode(CS_PIN_1, OUTPUT);
    pinMode(CS_PIN_2, OUTPUT);
    pinMode(STEP_PIN_1, OUTPUT);
    pinMode(STEP_PIN_2, OUTPUT);
    pinMode(DIR_PIN_1, OUTPUT);
    pinMode(DIR_PIN_2, OUTPUT);
    
    digitalWrite(EN_PIN, HIGH);  // Disabled by default (HIGH = disabled)
    digitalWrite(CS_PIN_1, HIGH);
    digitalWrite(CS_PIN_2, HIGH);
    digitalWrite(STEP_PIN_1, LOW);
    digitalWrite(STEP_PIN_2, LOW);
    digitalWrite(DIR_PIN_1, LOW);
    digitalWrite(DIR_PIN_2, LOW);
    
    // Initialize SPI
    SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN);
    delay(100);
    
    // Configure drivers
    configureDriver(driver1, "Motor 1");
    configureDriver(driver2, "Motor 2");
    
    Serial.printf("Default speed: %dµs between steps\n", SPEED_DEFAULT);
    Serial.println("Motors DISABLED by default");
    Serial.println("  Press START to enable motors");
    Serial.println("  Press SELECT to disable motors");
    Serial.println("Motor Control ready");
    Serial.println("=====================================\n");
}

void startMotor1Clockwise() {
    if (!motorsEnabled) return;  // Don't run if disabled
    
    if (motor1State != RUNNING_CW) {
        digitalWrite(DIR_PIN_1, HIGH);
        motor1State = RUNNING_CW;
        Serial.println("Motor 1: Clockwise (UP)");
    }
}

void startMotor1CounterClockwise() {
    if (!motorsEnabled) return;  // Don't run if disabled
    
    if (motor1State != RUNNING_CCW) {
        digitalWrite(DIR_PIN_1, LOW);
        motor1State = RUNNING_CCW;
        Serial.println("Motor 1: Counter-Clockwise (DOWN)");
    }
}

void stopMotor1() {
    if (motor1State != STOPPED) {
        motor1State = STOPPED;
        Serial.println("Motor 1: Stopped");
    }
}

void startMotor2Clockwise() {
    if (!motorsEnabled) return;  // Don't run if disabled
    
    if (motor2State != RUNNING_CW) {
        digitalWrite(DIR_PIN_2, HIGH);
        motor2State = RUNNING_CW;
        Serial.println("Motor 2: Clockwise (RIGHT)");
    }
}

void startMotor2CounterClockwise() {
    if (!motorsEnabled) return;  // Don't run if disabled
    
    if (motor2State != RUNNING_CCW) {
        digitalWrite(DIR_PIN_2, LOW);
        motor2State = RUNNING_CCW;
        Serial.println("Motor 2: Counter-Clockwise (LEFT)");
    }
}

void stopMotor2() {
    if (motor2State != STOPPED) {
        motor2State = STOPPED;
        Serial.println("Motor 2: Stopped");
    }
}

void incrementSpeed() {
    // Decrease delay = faster speed
    int newSpeed = currentSpeed - SPEED_STEP;
    if (newSpeed < SPEED_MIN) newSpeed = SPEED_MIN;
    
    if (newSpeed != currentSpeed) {
        currentSpeed = newSpeed;
        printSpeedInfo();
    }
}

void decrementSpeed() {
    // Increase delay = slower speed
    int newSpeed = currentSpeed + SPEED_STEP;
    if (newSpeed > SPEED_MAX) newSpeed = SPEED_MAX;
    
    if (newSpeed != currentSpeed) {
        currentSpeed = newSpeed;
        printSpeedInfo();
    }
}

void startSpeedRampUp() {
    speedRampMode = RAMP_SPEED_UP;
    lastSpeedUpdate = millis();
}

void startSpeedRampDown() {
    speedRampMode = RAMP_SPEED_DOWN;
    lastSpeedUpdate = millis();
}

void stopSpeedRamp() {
    if (speedRampMode != RAMP_NONE) {
        printSpeedInfo();
    }
    speedRampMode = RAMP_NONE;
}

void enableMotors() {
    if (!motorsEnabled) {
        digitalWrite(EN_PIN, LOW);  // LOW = enabled
        motorsEnabled = true;
        Serial.println("\n✓ MOTORS ENABLED");
        printSpeedInfo();
    }
}

void disableMotors() {
    if (motorsEnabled) {
        digitalWrite(EN_PIN, HIGH);  // HIGH = disabled
        motorsEnabled = false;
        motor1State = STOPPED;
        motor2State = STOPPED;
        Serial.println("\n✗ MOTORS DISABLED");
    }
}

bool areMotorsEnabled() {
    return motorsEnabled;
}

void update() {
    // Handle speed ramping
    if (speedRampMode != RAMP_NONE) {
        uint32_t now = millis();
        if (now - lastSpeedUpdate >= SPEED_RAMP_INTERVAL) {
            lastSpeedUpdate = now;
            
            if (speedRampMode == RAMP_SPEED_UP) {
                // Ramp up = decrease delay
                int newSpeed = currentSpeed - SPEED_RAMP_STEP;
                if (newSpeed < SPEED_MIN) {
                    newSpeed = SPEED_MIN;
                    stopSpeedRamp();
                }
                currentSpeed = newSpeed;
            } 
            else if (speedRampMode == RAMP_SPEED_DOWN) {
                // Ramp down = increase delay
                int newSpeed = currentSpeed + SPEED_RAMP_STEP;
                if (newSpeed > SPEED_MAX) {
                    newSpeed = SPEED_MAX;
                    stopSpeedRamp();
                }
                currentSpeed = newSpeed;
            }
        }
    }
    
    // Only step motors if enabled
    if (!motorsEnabled) {
        return;
    }
    
    uint32_t now = micros();
    
    // Update Motor 1 - non-blocking stepping
    if (motor1State != STOPPED) {
        if (now - lastStep1 >= (uint32_t)currentSpeed) {
            stepMotor1();
            lastStep1 = now;
        }
    }
    
    // Update Motor 2 - non-blocking stepping
    if (motor2State != STOPPED) {
        if (now - lastStep2 >= (uint32_t)currentSpeed) {
            stepMotor2();
            lastStep2 = now;
        }
    }
}

bool isMotor1Running() {
    return motor1State != STOPPED;
}

bool isMotor2Running() {
    return motor2State != STOPPED;
}

int getCurrentSpeed() {
    return currentSpeed;
}

} // namespace MotorControl
