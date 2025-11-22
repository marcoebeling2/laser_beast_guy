#include <Arduino.h>
#include <TMCStepper.h>

/*
  Dual TMC2130 Motor Control Demo
  ESP32 DevKit DOIT V1
  
  This code demonstrates:
  - Moving Motor 1 individually
  - Moving Motor 2 individually
  - Moving both motors simultaneously
  - Different speeds and directions
  
  WIRING (same as test code):
  ═══════════════════════════════════════════════════════════════
  SHARED:
    MOSI  → GPIO 23    |  EN   → GPIO 21
    MISO  → GPIO 19    |  VIO  → 3.3V
    SCK   → GPIO 18    |  GND  → GND
                       |  VM   → 24V
  
  MOTOR 1:               MOTOR 2:
    CS   → GPIO 16         CS   → GPIO 17
    DIR  → GPIO 14         DIR  → GPIO 27
    STEP → GPIO 13         STEP → GPIO 26
*/

// ========== Pin Definitions ==========
#define MOSI_PIN    23
#define MISO_PIN    19
#define SCK_PIN     18
#define EN_PIN      21

// Motor 1 pins
#define CS_PIN_1    16
#define DIR_PIN_1   14
#define STEP_PIN_1  13

// Motor 2 pins
#define CS_PIN_2    17
#define DIR_PIN_2   27
#define STEP_PIN_2  26

// Motor configuration
#define R_SENSE     0.11f
#define MOTOR_CURRENT 840  // mA
#define MICROSTEPS    16   // 1, 2, 4, 8, 16, 32, 64, 128, 256

// Create driver objects
TMC2130Stepper driver1(CS_PIN_1, R_SENSE, MOSI_PIN, MISO_PIN, SCK_PIN);
TMC2130Stepper driver2(CS_PIN_2, R_SENSE, MOSI_PIN, MISO_PIN, SCK_PIN);

// ========== Motor Control Functions ==========

void stepMotor1(int steps, int delayMicros, bool clockwise) {
  digitalWrite(DIR_PIN_1, clockwise ? HIGH : LOW);
  
  for (int i = 0; i < abs(steps); i++) {
    digitalWrite(STEP_PIN_1, HIGH);
    delayMicroseconds(2);  // Minimum pulse width
    digitalWrite(STEP_PIN_1, LOW);
    delayMicroseconds(delayMicros);
  }
}

void stepMotor2(int steps, int delayMicros, bool clockwise) {
  digitalWrite(DIR_PIN_2, clockwise ? HIGH : LOW);
  
  for (int i = 0; i < abs(steps); i++) {
    digitalWrite(STEP_PIN_2, HIGH);
    delayMicroseconds(2);
    digitalWrite(STEP_PIN_2, LOW);
    delayMicroseconds(delayMicros);
  }
}

void stepBothMotors(int steps, int delayMicros, bool motor1_cw, bool motor2_cw) {
  digitalWrite(DIR_PIN_1, motor1_cw ? HIGH : LOW);
  digitalWrite(DIR_PIN_2, motor2_cw ? HIGH : LOW);
  
  for (int i = 0; i < abs(steps); i++) {
    // Step both motors simultaneously
    digitalWrite(STEP_PIN_1, HIGH);
    digitalWrite(STEP_PIN_2, HIGH);
    delayMicroseconds(2);
    digitalWrite(STEP_PIN_1, LOW);
    digitalWrite(STEP_PIN_2, LOW);
    delayMicroseconds(delayMicros);
  }
}

// Alternative: Independent stepping for different speeds
void stepBothMotorsIndependent(int steps1, int steps2, int delay1, int delay2, 
                                bool motor1_cw, bool motor2_cw) {
  digitalWrite(DIR_PIN_1, motor1_cw ? HIGH : LOW);
  digitalWrite(DIR_PIN_2, motor2_cw ? HIGH : LOW);
  
  int maxSteps = max(abs(steps1), abs(steps2));
  
  for (int i = 0; i < maxSteps; i++) {
    // Step motor 1 if still has steps
    if (i < abs(steps1)) {
      digitalWrite(STEP_PIN_1, HIGH);
      delayMicroseconds(2);
      digitalWrite(STEP_PIN_1, LOW);
      delayMicroseconds(delay1);
    }
    
    // Step motor 2 if still has steps
    if (i < abs(steps2)) {
      digitalWrite(STEP_PIN_2, HIGH);
      delayMicroseconds(2);
      digitalWrite(STEP_PIN_2, LOW);
      delayMicroseconds(delay2);
    }
  }
}

void configureDriver(TMC2130Stepper &driver, const char* name) {
  Serial.print("Configuring ");
  Serial.print(name);
  Serial.println("...");
  
  driver.begin();
  driver.toff(4);                    // Enable driver
  driver.rms_current(MOTOR_CURRENT); // Set current
  driver.microsteps(MICROSTEPS);     // Set microstepping
  driver.pwm_autoscale(true);        // Auto-tune PWM
  driver.en_pwm_mode(true);          // Enable StealthChop
  
  // Optional: Disable diagnostics to prevent false errors
  driver.diag0_error(0);
  driver.diag0_otpw(0);
  driver.diag1_stall(0);
  
  delay(100);
}

void printStatus(TMC2130Stepper &driver, const char* name) {
  uint32_t drv_status = driver.DRV_STATUS();
  Serial.print(name);
  Serial.print(" DRV_STATUS: 0x");
  Serial.print(drv_status, HEX);
  
  // Check for real errors (not false positives)
  if (drv_status & 0x04000000) Serial.print(" [TEMP_WARN]");
  if (drv_status & 0x08000000) Serial.print(" [TEMP_ERROR]");
  
  Serial.println();
}

// ========== Setup ==========

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║   DUAL TMC2130 MOTOR CONTROL DEMO     ║");
  Serial.println("║        ESP32 DevKit DOIT V1            ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  // Setup pins
  pinMode(EN_PIN, OUTPUT);
  pinMode(CS_PIN_1, OUTPUT);
  pinMode(CS_PIN_2, OUTPUT);
  pinMode(STEP_PIN_1, OUTPUT);
  pinMode(STEP_PIN_2, OUTPUT);
  pinMode(DIR_PIN_1, OUTPUT);
  pinMode(DIR_PIN_2, OUTPUT);
  
  digitalWrite(EN_PIN, HIGH);  // Disabled
  digitalWrite(CS_PIN_1, HIGH);
  digitalWrite(CS_PIN_2, HIGH);
  digitalWrite(STEP_PIN_1, LOW);
  digitalWrite(STEP_PIN_2, LOW);
  digitalWrite(DIR_PIN_1, LOW);
  digitalWrite(DIR_PIN_2, LOW);
  
  // Initialize SPI
  Serial.println("Initializing SPI...");
  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN);
  delay(100);
  
  // Configure drivers
  configureDriver(driver1, "Motor 1");
  configureDriver(driver2, "Motor 2");
  
  Serial.println("\n✓ Both drivers configured");
  Serial.print("Current: ");
  Serial.print(MOTOR_CURRENT);
  Serial.println(" mA");
  Serial.print("Microstepping: 1/");
  Serial.println(MICROSTEPS);
  
  // Enable both drivers
  Serial.println("\nEnabling drivers...");
  digitalWrite(EN_PIN, LOW);
  delay(500);
  
  // Check status
  printStatus(driver1, "Motor 1");
  printStatus(driver2, "Motor 2");
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║        STARTING DEMO SEQUENCE          ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  delay(2000);
  
  // ========== DEMO SEQUENCE ==========
  
  // Demo 1: Motor 1 Only
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.println("DEMO 1: Motor 1 - Clockwise");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepMotor1(200 * MICROSTEPS, 1000, true);  // 1 full rotation
  delay(1000);
  
  Serial.println("\nDEMO 2: Motor 1 - Counter-Clockwise");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepMotor1(200 * MICROSTEPS, 1000, false);  // 1 full rotation back
  delay(1000);
  
  // Demo 2: Motor 2 Only
  Serial.println("\nDEMO 3: Motor 2 - Clockwise");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepMotor2(200 * MICROSTEPS, 1000, true);
  delay(1000);
  
  Serial.println("\nDEMO 4: Motor 2 - Counter-Clockwise");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepMotor2(200 * MICROSTEPS, 1000, false);
  delay(1000);
  
  // Demo 3: Both motors same direction
  Serial.println("\nDEMO 5: Both Motors - Clockwise Together");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepBothMotors(200 * MICROSTEPS, 1000, true, true);
  delay(1000);
  
  Serial.println("\nDEMO 6: Both Motors - Counter-Clockwise Together");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepBothMotors(200 * MICROSTEPS, 1000, false, false);
  delay(1000);
  
  // Demo 4: Both motors opposite directions
  Serial.println("\nDEMO 7: Both Motors - Opposite Directions");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepBothMotors(200 * MICROSTEPS, 1000, true, false);
  delay(1000);
  
  // Demo 5: Different speeds
  Serial.println("\nDEMO 8: Motor 1 Fast, Motor 2 Slow");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  stepBothMotorsIndependent(200 * MICROSTEPS, 100 * MICROSTEPS, 
                            500, 2000, true, true);
  delay(1000);
  
  // Demo 6: Speed variations
  Serial.println("\nDEMO 9: Motor 1 - Speed Ramp Up");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  digitalWrite(DIR_PIN_1, HIGH);
  for (int i = 0; i < 200 * MICROSTEPS; i++) {
    int speed = map(i, 0, 200 * MICROSTEPS, 2000, 500);
    digitalWrite(STEP_PIN_1, HIGH);
    delayMicroseconds(2);
    digitalWrite(STEP_PIN_1, LOW);
    delayMicroseconds(speed);
  }
  delay(1000);
  
  // Demo 7: Oscillation
  Serial.println("\nDEMO 10: Both Motors - Oscillation Pattern");
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  for (int i = 0; i < 5; i++) {
    stepBothMotors(50 * MICROSTEPS, 800, true, true);
    delay(200);
    stepBothMotors(50 * MICROSTEPS, 800, false, false);
    delay(200);
  }
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║         DEMO SEQUENCE COMPLETE         ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  // Final status check
  printStatus(driver1, "Motor 1");
  printStatus(driver2, "Motor 2");
  
  Serial.println("\n→ Entering continuous loop mode...\n");
}

// ========== Loop ==========

void loop() {
  // Continuous pattern: alternating motors
  Serial.println("Loop: Motor 1 CW → Motor 2 CW → Both CW → Both CCW");
  
  // Motor 1
  stepMotor1(100 * MICROSTEPS, 1000, true);
  delay(500);
  
  // Motor 2
  stepMotor2(100 * MICROSTEPS, 1000, true);
  delay(500);
  
  // Both clockwise
  stepBothMotors(100 * MICROSTEPS, 1000, true, true);
  delay(500);
  
  // Both counter-clockwise
  stepBothMotors(100 * MICROSTEPS, 1000, false, false);
  delay(500);
  
  // Status check every loop
  printStatus(driver1, "M1");
  printStatus(driver2, "M2");
  Serial.println();
  
  delay(2000);
}

/*
  USAGE NOTES:
  ═══════════════════════════════════════════════════════════════
  
  STEP CALCULATION:
  ────────────────
  Full steps per revolution = 200 (for 1.8° stepper)
  With 16x microstepping = 200 × 16 = 3200 steps per revolution
  
  Half revolution = 1600 steps
  Quarter revolution = 800 steps
  
  SPEED CONTROL:
  ──────────────
  delayMicros = delay between steps
  Smaller delay = faster speed
  
  Typical values:
  - 2000 µs = slow, smooth
  - 1000 µs = medium speed
  - 500 µs = fast
  - 200 µs = very fast (may skip steps if too fast)
  
  FUNCTIONS AVAILABLE:
  ────────────────────
  1. stepMotor1(steps, speed, direction)
     - Move only Motor 1
     
  2. stepMotor2(steps, speed, direction)
     - Move only Motor 2
     
  3. stepBothMotors(steps, speed, dir1, dir2)
     - Move both motors synchronized
     - Same number of steps
     
  4. stepBothMotorsIndependent(steps1, steps2, speed1, speed2, dir1, dir2)
     - Move both motors independently
     - Different steps and speeds
  
  DIRECTION:
  ──────────
  true = clockwise
  false = counter-clockwise
  
  CUSTOMIZATION:
  ──────────────
  Change MOTOR_CURRENT (line 49) to adjust motor power (default 840mA)
  Change MICROSTEPS (line 50) for resolution vs torque tradeoff
  
  TROUBLESHOOTING:
  ────────────────
  If motors skip steps:
  - Increase delayMicros (slow down)
  - Increase motor current
  - Check mechanical load
  
  If motors vibrate/make noise:
  - Adjust MICROSTEPS
  - Enable StealthChop (already enabled)
  - Check motor wiring
  
  If "short to ground" errors appear:
  - These are false positives without motors connected
  - Connect real motors to eliminate
  - Or ignore if SPI tests passed
*/