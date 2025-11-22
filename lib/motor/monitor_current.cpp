#include <Arduino.h>
#include <TMCStepper.h>

/*
  TMC2130 Silent Mode with WORKING Load Monitoring
  Fixed: Current control now works properly!
  
  PIN CONNECTIONS:
  - EN    → GPIO 21
  - DIR   → GPIO 14
  - STEP  → GPIO 13
  - CS    → GPIO 16
  - MOSI  → GPIO 23
  - MISO  → GPIO 19
  - SCK   → GPIO 18
*/

// Pin definitions
#define CS_PIN      16
#define MOSI_PIN    23
#define MISO_PIN    19
#define SCK_PIN     18
#define EN_PIN      21
#define DIR_PIN     14
#define STEP_PIN    13

// Motor configuration
#define R_SENSE     0.11f
#define MOTOR_CURRENT 600   // 600mA for normal operation
#define MICROSTEPS  16

// IRUN/IHOLD values (0-31 scale)
// Formula: IRUN ≈ (Current_mA * 32 * 1.41 * R_SENSE) / 325
// For 600mA: IRUN ≈ 10
// For 400mA: IRUN ≈ 7
// For 200mA: IRUN ≈ 3
#define IRUN_VALUE  10  // Adjust this for desired torque
#define IHOLD_VALUE 5   // Half of IRUN for standstill

// Load detection thresholds
#define OVERLOAD_THRESHOLD 20
#define HIGH_LOAD_THRESHOLD 35

// Create driver object
TMC2130Stepper driver(CS_PIN, R_SENSE, MOSI_PIN, MISO_PIN, SCK_PIN);

// Load monitoring
uint8_t baseline_pwm_scale = 0;
bool load_baseline_set = false;

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n========================================");
  Serial.println("TMC2130 SILENT MODE - FIXED VERSION");
  Serial.println("========================================\n");
  
  pinMode(CS_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  
  digitalWrite(CS_PIN, HIGH);
  digitalWrite(EN_PIN, HIGH);
  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, LOW);
  
  Serial.println("Initializing SPI...");
  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, CS_PIN);
  delay(100);
  
  Serial.println("Configuring TMC2130...\n");
  driver.begin();
  
  // Basic configuration
  driver.toff(0);
  delay(10);
  
  driver.toff(4);
  driver.blank_time(24);
  driver.hysteresis_start(3);
  driver.hysteresis_end(1);
  driver.TPOWERDOWN(128);
  
  // Set current using DIRECT register write (this works!)
  driver.ihold(IHOLD_VALUE);
  driver.irun(IRUN_VALUE);
  driver.iholddelay(10);
  
  delay(10);
  
  driver.microsteps(MICROSTEPS);
  
  // stealthChop for silent operation
  driver.en_pwm_mode(true);
  driver.pwm_autoscale(true);
  driver.pwm_freq(1);
  driver.pwm_grad(4);
  driver.pwm_ampl(128);
  driver.TPWMTHRS(500);
  
  delay(100);
  
  // Enable driver
  digitalWrite(EN_PIN, LOW);
  Serial.println("✓ Driver enabled");
  
  delay(500);
  
  // Verify configuration
  uint32_t ihold_irun = driver.IHOLD_IRUN();
  uint8_t ihold = (ihold_irun >> 0) & 0x1F;
  uint8_t irun = (ihold_irun >> 8) & 0x1F;
  
  Serial.println("\n✓ Configuration complete!");
  Serial.println("\nSettings:");
  Serial.print("  Target Current: ");
  Serial.print(MOTOR_CURRENT);
  Serial.println(" mA");
  Serial.print("  IRUN: ");
  Serial.print(irun);
  Serial.print(" / IHOLD: ");
  Serial.println(ihold);
  Serial.print("  Microstepping: 1/");
  Serial.println(MICROSTEPS);
  Serial.println("  Mode: stealthChop (SILENT)");
  
  if (irun == 0) {
    Serial.println("\n⚠️  WARNING: IRUN = 0, motor will be very weak!");
  }
  
  Serial.println("\n=== Load Monitoring Active ===");
  Serial.println("Calibrating baseline...\n");
  
  delay(2000);
}

void loop() {
  static unsigned long step_count = 0;
  static unsigned long last_print = 0;
  static unsigned long last_dir_change = 0;
  static unsigned long last_load_check = 0;
  static bool direction = false;
  
  unsigned long now = millis();
  
  // Calibration
  if (!load_baseline_set && now > 3000) {
    uint32_t pwm_scale_reg = driver.PWM_SCALE();
    baseline_pwm_scale = pwm_scale_reg & 0xFF;
    load_baseline_set = true;
    
    Serial.println("\n✓ Baseline calibration complete!");
    Serial.print("  Normal PWM_SCALE: ");
    Serial.println(baseline_pwm_scale);
    Serial.println("\nMonitoring for overload...");
    Serial.println("Try holding motor shaft to test!\n");
  }
  
  // Direction change
  if (now - last_dir_change >= 4000) {
    direction = !direction;
    digitalWrite(DIR_PIN, direction ? HIGH : LOW);
    
    Serial.println("\n>>> DIRECTION CHANGE <<<\n");
    last_dir_change = now;
  }
  
  // Status print
  if (now - last_print >= 1000) {
    uint32_t pwm_scale_reg = driver.PWM_SCALE();
    uint8_t pwm_scale = pwm_scale_reg & 0xFF;
    
    Serial.print("Steps: ");
    Serial.print(step_count);
    Serial.print(" | PWM: ");
    Serial.print(pwm_scale);
    
    if (load_baseline_set) {
      int8_t delta = baseline_pwm_scale - pwm_scale;
      Serial.print(" | Load: ");
      
      if (pwm_scale < OVERLOAD_THRESHOLD) {
        Serial.print("OVERLOAD");
      } else if (pwm_scale < HIGH_LOAD_THRESHOLD) {
        Serial.print("HIGH");
      } else {
        Serial.print("NORMAL");
      }
      
      Serial.print(" (Δ");
      Serial.print(delta > 0 ? "+" : "");
      Serial.print(delta);
      Serial.print(")");
    }
    
    Serial.println();
    last_print = now;
  }
  
  // Load detection
  if (load_baseline_set && now - last_load_check >= 500) {
    uint32_t pwm_scale_reg = driver.PWM_SCALE();
    uint8_t pwm_scale = pwm_scale_reg & 0xFF;
    
    if (pwm_scale < OVERLOAD_THRESHOLD) {
      Serial.println("\n🛑 OVERLOAD DETECTED! 🛑");
      Serial.print("   PWM_SCALE dropped to: ");
      Serial.println(pwm_scale);
      Serial.println("   Motor blocked or excessive load\n");
    }
    
    last_load_check = now;
  }
  
  // Generate step
  digitalWrite(STEP_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(STEP_PIN, LOW);
  
  step_count++;
  delayMicroseconds(5000);
}

/*
  CURRENT ADJUSTMENT GUIDE:
  
  To change motor torque, adjust IRUN_VALUE (0-31):
  
  IRUN | Approx Current | Use Case
  -----|----------------|---------------------------
  1-2  | 50-100mA      | Testing, very weak
  5-7  | 200-400mA     | Light loads, low power
  10-15| 500-800mA     | Normal operation
  20-25| 1000-1400mA   | Heavy loads, max torque
  31   | Maximum       | Not recommended (overheating)
  
  For your 0.8A rated motor:
  - IRUN=10 ≈ 600mA (75% of rated, good balance)
  - IRUN=13 ≈ 800mA (100% of rated, max safe)
  - IRUN=15 ≈ 900mA (slightly over, use with caution)
  
  IHOLD should be about 50-60% of IRUN for standstill.
  
  THE FIX:
  
  The TMCStepper library's rms_current() function had issues.
  Using ihold() and irun() directly fixes the problem!
  
  Now you have full control over motor current and can:
  ✓ Adjust torque as needed
  ✓ Detect overload conditions
  ✓ Run silently with stealthChop
  ✓ Monitor load via PWM_SCALE
*/