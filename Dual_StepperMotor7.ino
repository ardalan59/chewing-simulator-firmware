/*
 * Chewing Simulator - GUI Compatible Version
 * X-Axis: A4988 Driver
 * Z-Axis: TB6600 Driver
 * 
 * This version is designed to work with the GUI application
 * Supports jogging, zero setting, and automatic cycling
 */

#include <TimerOne.h>

// ===== PIN DEFINITIONS =====
#define X_DIR_PIN 7
#define X_STEP_PIN 4
#define Z_DIR_PIN 5
#define Z_STEP_PIN 2
#define STATUS_LED LED_BUILTIN

// ===== MOTOR STATE =====
struct AxisState {
  int stepPin;
  int dirPin;
  long currentPosition;
  long zeroPosition;
  unsigned int stepDelay;      // Microseconds between steps
  unsigned int pulseWidth;      // Pulse width in microseconds
};

AxisState xAxis;
AxisState zAxis;

// ===== CONFIGURATION =====
struct Config {
  long xDistance;              // Steps per cycle
  long zDistance;
  unsigned long cycleDelay;    // Delay between cycles (ms)
  unsigned long maxCycles;     // 0 = infinite
  bool autoMode;               // true = automatic cycling, false = manual
} config;

// ===== GLOBAL STATE =====
unsigned long cycleCount = 0;
bool systemRunning = false;
String inputBuffer = "";

// For automatic cycling
enum CycleState {
  CYCLE_IDLE,
  CYCLE_FORWARD,
  CYCLE_PAUSE_FWD,
  CYCLE_BACKWARD,
  CYCLE_PAUSE_BACK
};
CycleState cycleState = CYCLE_IDLE;
unsigned long lastCycleTime = 0;

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  
  // Configure pins
  pinMode(X_STEP_PIN, OUTPUT);
  pinMode(X_DIR_PIN, OUTPUT);
  pinMode(Z_STEP_PIN, OUTPUT);
  pinMode(Z_DIR_PIN, OUTPUT);
  pinMode(STATUS_LED, OUTPUT);
  
  // Initialize X-Axis
  xAxis.stepPin = X_STEP_PIN;
  xAxis.dirPin = X_DIR_PIN;
  xAxis.currentPosition = 0;
  xAxis.zeroPosition = 0;
  xAxis.stepDelay = 1000;      // Default: 1000µs = moderate speed
  xAxis.pulseWidth = 5;
  
  // Initialize Z-Axis
  zAxis.stepPin = Z_STEP_PIN;
  zAxis.dirPin = Z_DIR_PIN;
  zAxis.currentPosition = 0;
  zAxis.zeroPosition = 0;
  zAxis.stepDelay = 1500;
  zAxis.pulseWidth = 5;
  
  // Initialize config
  config.xDistance = 800;
  config.zDistance = 400;
  config.cycleDelay = 500;
  config.maxCycles = 0;        // Infinite by default
  config.autoMode = false;
  
  // Setup timer for LED blink
  Timer1.initialize(500000);   // 500ms
  Timer1.attachInterrupt(timerCallback);
  
  Serial.println(F("=== Chewing Simulator v3.0 - GUI Edition ==="));
  Serial.println(F("Ready for commands"));
  Serial.println(F("Use GUI or type 'help' for manual commands"));
  
  delay(100);
}

// ===== MAIN LOOP =====
void loop() {
  // Process serial commands from GUI
  processSerialInput();
  
  // Run automatic cycle if enabled
  if (config.autoMode && systemRunning) {
    runAutoCycle();
  }
  
  delay(1); // Small delay for stability
}

// ===== SERIAL INPUT PROCESSING =====
void processSerialInput() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    
    if (c == '\n' || c == '\r') {
      if (inputBuffer.length() > 0) {
        processCommand(inputBuffer);
        inputBuffer = "";
      }
    } else {
      inputBuffer += c;
    }
  }
}

// ===== COMMAND PROCESSOR =====
void processCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  
  // JOG commands for manual movement
  if (cmd.startsWith("JOG X ")) {
    long steps = cmd.substring(6).toInt();
    jogAxis(&xAxis, steps);
    Serial.print(F("X Position: ")); Serial.println(xAxis.currentPosition);
  }
  else if (cmd.startsWith("JOG Z ")) {
    long steps = cmd.substring(6).toInt();
    jogAxis(&zAxis, steps);
    Serial.print(F("Z Position: ")); Serial.println(zAxis.currentPosition);
  }
  
  // ZERO position commands
  else if (cmd == "ZERO X") {
    xAxis.zeroPosition = xAxis.currentPosition;
    Serial.print(F("X Zero set at: ")); Serial.println(xAxis.zeroPosition);
  }
  else if (cmd == "ZERO Z") {
    zAxis.zeroPosition = zAxis.currentPosition;
    Serial.print(F("Z Zero set at: ")); Serial.println(zAxis.zeroPosition);
  }
  else if (cmd == "ZERO ALL") {
    xAxis.zeroPosition = xAxis.currentPosition;
    zAxis.zeroPosition = zAxis.currentPosition;
    Serial.println(F("All axes zeroed"));
    Serial.print(F("X Zero: ")); Serial.println(xAxis.zeroPosition);
    Serial.print(F("Z Zero: ")); Serial.println(zAxis.zeroPosition);
  }
  
  // GO TO ZERO
  else if (cmd == "GOTO ZERO") {
    Serial.println(F("Moving to zero..."));
    moveToPosition(&xAxis, xAxis.zeroPosition);
    moveToPosition(&zAxis, zAxis.zeroPosition);
    Serial.println(F("At zero position"));
  }
  
  // SET parameter commands
  else if (cmd.startsWith("SET X_DIST ")) {
    config.xDistance = cmd.substring(11).toInt();
    Serial.print(F("X Distance: ")); Serial.println(config.xDistance);
  }
  else if (cmd.startsWith("SET X_SPEED ")) {
    xAxis.stepDelay = cmd.substring(12).toInt();
    Serial.print(F("X Speed: ")); Serial.print(xAxis.stepDelay); Serial.println(F("µs"));
  }
  else if (cmd.startsWith("SET X_PULSE ")) {
    xAxis.pulseWidth = cmd.substring(12).toInt();
    Serial.print(F("X Pulse: ")); Serial.print(xAxis.pulseWidth); Serial.println(F("µs"));
  }
  else if (cmd.startsWith("SET Z_DIST ")) {
    config.zDistance = cmd.substring(11).toInt();
    Serial.print(F("Z Distance: ")); Serial.println(config.zDistance);
  }
  else if (cmd.startsWith("SET Z_SPEED ")) {
    zAxis.stepDelay = cmd.substring(12).toInt();
    Serial.print(F("Z Speed: ")); Serial.print(zAxis.stepDelay); Serial.println(F("µs"));
  }
  else if (cmd.startsWith("SET Z_PULSE ")) {
    zAxis.pulseWidth = cmd.substring(12).toInt();
    Serial.print(F("Z Pulse: ")); Serial.print(zAxis.pulseWidth); Serial.println(F("µs"));
  }
  else if (cmd.startsWith("SET CYCLES ")) {
    config.maxCycles = cmd.substring(11).toInt();
    if (config.maxCycles == 0) {
      Serial.println(F("Mode: Infinite cycles"));
    } else {
      Serial.print(F("Max cycles: ")); Serial.println(config.maxCycles);
    }
  }
  
  // START/STOP commands
  else if (cmd == "START") {
    config.autoMode = true;
    systemRunning = true;
    cycleCount = 0;
    cycleState = CYCLE_FORWARD;
    lastCycleTime = millis();
    Serial.println(F(">>> AUTO CYCLE STARTED <<<"));
  }
  else if (cmd == "STOP") {
    systemRunning = false;
    config.autoMode = false;
    Serial.println(F(">>> STOPPED <<<"));
    Serial.print(F("Completed cycles: ")); Serial.println(cycleCount);
  }
  else if (cmd == "EMERGENCY") {
    systemRunning = false;
    config.autoMode = false;
    cycleState = CYCLE_IDLE;
    Serial.println(F("!!! EMERGENCY STOP !!!"));
  }
  
  // STATUS command
  else if (cmd == "STATUS") {
    printStatus();
  }
  else if (cmd == "HELP") {
    printHelp();
  }
  
  else {
    Serial.println(F("Unknown command. Type 'help' for command list."));
  }
}

// ===== JOG AXIS (MANUAL MOVEMENT) =====
void jogAxis(AxisState* axis, long steps) {
  // Determine direction
  bool direction = (steps > 0);
  digitalWrite(axis->dirPin, direction ? HIGH : LOW);
  delayMicroseconds(10); // Direction setup time
  
  // Move the specified number of steps
  long absSteps = abs(steps);
  for (long i = 0; i < absSteps; i++) {
    digitalWrite(axis->stepPin, HIGH);
    delayMicroseconds(axis->pulseWidth);
    digitalWrite(axis->stepPin, LOW);
    delayMicroseconds(axis->stepDelay);
    
    // Update position
    if (direction) {
      axis->currentPosition++;
    } else {
      axis->currentPosition--;
    }
  }
}

// ===== MOVE TO ABSOLUTE POSITION =====
void moveToPosition(AxisState* axis, long targetPosition) {
  long stepsToMove = targetPosition - axis->currentPosition;
  if (stepsToMove != 0) {
    jogAxis(axis, stepsToMove);
  }
}

// ===== AUTOMATIC CYCLE EXECUTION =====
void runAutoCycle() {
  unsigned long currentTime = millis();
  
  switch (cycleState) {
    case CYCLE_FORWARD:
      // Move forward from zero SYNCHRONOUSLY
      moveBothAxesSynchronous(
        xAxis.zeroPosition + config.xDistance,
        zAxis.zeroPosition + config.zDistance
      );
      cycleState = CYCLE_PAUSE_FWD;
      lastCycleTime = currentTime;
      break;
      
    case CYCLE_PAUSE_FWD:
      if (currentTime - lastCycleTime >= config.cycleDelay) {
        cycleState = CYCLE_BACKWARD;
      }
      break;
      
    case CYCLE_BACKWARD:
      // Move back to zero SYNCHRONOUSLY
      moveBothAxesSynchronous(
        xAxis.zeroPosition,
        zAxis.zeroPosition
      );
      cycleState = CYCLE_PAUSE_BACK;
      lastCycleTime = currentTime;
      cycleCount++;
      
      // Print progress every 10 cycles
      if (cycleCount % 10 == 0) {
        Serial.print(F("Cycles: ")); Serial.println(cycleCount);
      }
      
      // Check if reached max cycles
      if (config.maxCycles > 0 && cycleCount >= config.maxCycles) {
        systemRunning = false;
        Serial.println(F(">>> COMPLETED ALL CYCLES <<<"));
        Serial.print(F("Total: ")); Serial.println(cycleCount);
      }
      break;
      
    case CYCLE_PAUSE_BACK:
      if (currentTime - lastCycleTime >= config.cycleDelay) {
        cycleState = CYCLE_FORWARD;
      }
      break;
      
    default:
      cycleState = CYCLE_IDLE;
      break;
  }
}

// ===== SYNCHRONIZED DUAL AXIS MOVEMENT =====
void moveBothAxesSynchronous(long targetX, long targetZ) {
  long stepsX = targetX - xAxis.currentPosition;
  long stepsZ = targetZ - zAxis.currentPosition;
  
  // Calculate absolute steps needed
  long absStepsX = abs(stepsX);
  long absStepsZ = abs(stepsZ);
  
  // Determine which axis needs more steps
  long maxSteps = max(absStepsX, absStepsZ);
  
  if (maxSteps == 0) return; // Already at target
  
  // Set directions
  bool dirX = (stepsX > 0);
  bool dirZ = (stepsZ > 0);
  digitalWrite(xAxis.dirPin, dirX ? HIGH : LOW);
  digitalWrite(zAxis.dirPin, dirZ ? HIGH : LOW);
  delayMicroseconds(10); // Direction setup time
  
  // Calculate step ratios for synchronization
  float ratioX = (float)absStepsX / maxSteps;
  float ratioZ = (float)absStepsZ / maxSteps;
  
  float accumulatorX = 0;
  float accumulatorZ = 0;
  
  // Use the slower motor's delay as base timing
  unsigned int baseDelay = max(xAxis.stepDelay, zAxis.stepDelay);
  
  // Execute synchronized movement
  for (long i = 0; i < maxSteps; i++) {
    unsigned long stepStartTime = micros();
    
    // Step X axis if needed
    accumulatorX += ratioX;
    if (accumulatorX >= 1.0 && absStepsX > 0) {
      digitalWrite(xAxis.stepPin, HIGH);
      delayMicroseconds(xAxis.pulseWidth);
      digitalWrite(xAxis.stepPin, LOW);
      
      if (dirX) {
        xAxis.currentPosition++;
      } else {
        xAxis.currentPosition--;
      }
      
      accumulatorX -= 1.0;
      absStepsX--;
    }
    
    // Step Z axis if needed
    accumulatorZ += ratioZ;
    if (accumulatorZ >= 1.0 && absStepsZ > 0) {
      digitalWrite(zAxis.stepPin, HIGH);
      delayMicroseconds(zAxis.pulseWidth);
      digitalWrite(zAxis.stepPin, LOW);
      
      if (dirZ) {
        zAxis.currentPosition++;
      } else {
        zAxis.currentPosition--;
      }
      
      accumulatorZ -= 1.0;
      absStepsZ--;
    }
    
    // Maintain consistent timing
    unsigned long stepDuration = micros() - stepStartTime;
    if (stepDuration < baseDelay) {
      delayMicroseconds(baseDelay - stepDuration);
    }
  }
}

// ===== TIMER CALLBACK =====
void timerCallback() {
  // Blink LED to show system is alive
  static bool ledState = false;
  ledState = !ledState;
  digitalWrite(STATUS_LED, ledState);
}

// ===== STATUS DISPLAY =====
void printStatus() {
  Serial.println(F("\n--- STATUS ---"));
  Serial.print(F("X Position: ")); Serial.print(xAxis.currentPosition);
  Serial.print(F(" (Zero: ")); Serial.print(xAxis.zeroPosition); Serial.println(F(")"));
  Serial.print(F("Z Position: ")); Serial.print(zAxis.currentPosition);
  Serial.print(F(" (Zero: ")); Serial.print(zAxis.zeroPosition); Serial.println(F(")"));
  Serial.print(F("Mode: ")); Serial.println(config.autoMode ? F("AUTO") : F("MANUAL"));
  Serial.print(F("Running: ")); Serial.println(systemRunning ? F("YES") : F("NO"));
  Serial.print(F("Cycles: ")); Serial.println(cycleCount);
  Serial.println(F("\n--- CONFIGURATION ---"));
  Serial.print(F("X: ")); Serial.print(config.xDistance); Serial.print(F(" steps @ "));
  Serial.print(xAxis.stepDelay); Serial.print(F("µs, pulse=")); 
  Serial.print(xAxis.pulseWidth); Serial.println(F("µs"));
  Serial.print(F("Z: ")); Serial.print(config.zDistance); Serial.print(F(" steps @ "));
  Serial.print(zAxis.stepDelay); Serial.print(F("µs, pulse=")); 
  Serial.print(zAxis.pulseWidth); Serial.println(F("µs"));
  Serial.println();
}

// ===== HELP =====
void printHelp() {
  Serial.println(F("\n=== COMMAND LIST ==="));
  Serial.println(F("Manual Control:"));
  Serial.println(F("  JOG X <steps>    - Move X axis (+ or -)"));
  Serial.println(F("  JOG Z <steps>    - Move Z axis (+ or -)"));
  Serial.println(F("\nZero Setting:"));
  Serial.println(F("  ZERO X           - Set X zero at current"));
  Serial.println(F("  ZERO Z           - Set Z zero at current"));
  Serial.println(F("  ZERO ALL         - Set both zeros"));
  Serial.println(F("  GOTO ZERO        - Move to zero position"));
  Serial.println(F("\nParameters:"));
  Serial.println(F("  SET X_DIST <n>   - X distance (steps)"));
  Serial.println(F("  SET X_SPEED <n>  - X speed (µs/step)"));
  Serial.println(F("  SET X_PULSE <n>  - X pulse width (µs)"));
  Serial.println(F("  SET Z_DIST <n>   - Z distance (steps)"));
  Serial.println(F("  SET Z_SPEED <n>  - Z speed (µs/step)"));
  Serial.println(F("  SET Z_PULSE <n>  - Z pulse width (µs)"));
  Serial.println(F("  SET CYCLES <n>   - Max cycles (0=infinite)"));
  Serial.println(F("\nControl:"));
  Serial.println(F("  START            - Start auto cycle"));
  Serial.println(F("  STOP             - Stop cycle"));
  Serial.println(F("  EMERGENCY        - Emergency stop"));
  Serial.println(F("  STATUS           - Show current status"));
  Serial.println(F("  HELP             - Show this help"));
  Serial.println();
}