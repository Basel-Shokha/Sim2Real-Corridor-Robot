/*
  ESP32 robot: two closed-loop motors + three VL53L1X ToF sensors + SH1106 OLED
  Based on three_sensors_working.ino and car_encoder_motors.ino.

  USB Serial Monitor: 115200 baud, line ending Newline (or Both NL & CR).
    A:20        Set motor A target to +20 encoder ticks / 50 ms
    B:20        Set motor B target to +20 encoder ticks / 50 ms
    M:20,20     Set both motor targets at once (recommended)
    M:20,-20    Opposite motor directions
    STOP        Immediately request zero motor PWM (within a control cycle)
    S           Same as STOP
    ?           Show command help

  Targets use the same user-facing sign convention as the original motor sketch:
  each entered target is NEGATED before being passed to the PID.
  OLED and Serial show RAW signed encoder deltas (ticks per 50 ms).

  The PID task never accesses I2C. All ToF and OLED I2C happens in loop().

  LIBRARY NOTE: This uses the legacy ArduPID 0.2.x API already present in
  car_encoder_motors.ino. ArduPID 1.x changed its API; keep the version
  with which your original motor sketch compiles (typically 0.2.1).
*/

#include <Arduino.h>
#include <Wire.h>
#include <ESP32Encoder.h>
#include <ArduPID.h>
#include <VL53L1X.h>             // Pololu VL53L1X library
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// ------------ Pins (unchanged from your working sketches) ------------
constexpr int I2C_SDA = 21;
constexpr int I2C_SCL = 22;

constexpr int MOTOR_A_DIRECTION_PIN = 12;
constexpr int MOTOR_A_PWM_PIN       = 13;
constexpr int MOTOR_B_DIRECTION_PIN = 4;
constexpr int MOTOR_B_PWM_PIN       = 25;

constexpr int MOT_A_ENCODER_A = 27;
constexpr int MOT_A_ENCODER_B = 26;
constexpr int MOT_B_ENCODER_A = 32;
constexpr int MOT_B_ENCODER_B = 33;

constexpr int BATTERY_PIN          = 34;
constexpr int LOW_BATTERY_LED_PIN  = 2;
constexpr float BATTERY_VOLTAGE_DIVIDER_FACTOR = 2.44f;
constexpr float LOW_BATTERY_THRESHOLD_V = 6.6f;
constexpr float ADC_MAX_VALUE = 4095.0f;
constexpr float ADC_LOGIC_LEVEL_V = 3.3f;

constexpr uint8_t XSHUT_PINS[3] = {5, 23, 18};
constexpr uint8_t TOF_ADDRESSES[3] = {0x30, 0x31, 0x32};
// Sensor order: 0 = Left, 1 = Front, 2 = Right.

// ------------ Update rates ------------
constexpr uint32_t PID_INTERVAL_MS      = 50;   // Retained from motor sketch
constexpr uint32_t TOF_INTERVAL_MS      = 50;   // Retained from ToF sketch
constexpr uint32_t OLED_INTERVAL_MS     = 200;  // 5 Hz display refresh
constexpr uint32_t SERIAL_INTERVAL_MS   = 150;
constexpr uint32_t BATTERY_INTERVAL_MS  = 1000;
constexpr uint32_t DISTANCE_STALE_MS    = 1000; // Show "---" if no new data

// ------------ Motor / PID ------------
ESP32Encoder encoderA;
ESP32Encoder encoderB;

ArduPID controllerA;
ArduPID controllerB;

double setpointA = 0, inputA = 0, outputA = 0;
double setpointB = 0, inputB = 0, outputB = 0;

constexpr double p = 0.4;
constexpr double i = 0.001;
constexpr double d = 0.05;
constexpr int SPEED_DEADBAND = 35;

// Shared between Arduino loop and the FreeRTOS PID task. A spinlock protects
// these 64-bit doubles from torn reads/writes on the 32-bit ESP32.
portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
double requestedA = 0, requestedB = 0; // Internal / inverted target signs
double measuredA = 0, measuredB = 0;   // Raw encoder ticks per 50 ms
bool motorsEnabled = false;           // Begin stopped; only commands start motion

// ------------ ToF sensors / OLED ------------
VL53L1X sensors[3];
bool sensorOK[3] = {false, false, false};
bool haveDistance[3] = {false, false, false};
uint16_t distanceMm[3] = {0, 0, 0};
uint32_t lastDistanceMs[3] = {0, 0, 0};

Adafruit_SH1106G display(128, 64, &Wire, -1);
bool oledOK = false;
float batteryVoltage = 0.0f;

// ------------ Actuator output (same driver convention as original) ------------
void motors(int speedA, int speedB) {
  if (abs(speedA) < SPEED_DEADBAND) speedA = 0;
  if (abs(speedB) < SPEED_DEADBAND) speedB = 0;

  if (speedA >= 0) {
    analogWrite(MOTOR_A_PWM_PIN, speedA);
    digitalWrite(MOTOR_A_DIRECTION_PIN, LOW);
  } else {
    analogWrite(MOTOR_A_PWM_PIN, 256 + speedA);
    digitalWrite(MOTOR_A_DIRECTION_PIN, HIGH);
  }

  if (speedB >= 0) {
    analogWrite(MOTOR_B_PWM_PIN, speedB);
    digitalWrite(MOTOR_B_DIRECTION_PIN, LOW);
  } else {
    analogWrite(MOTOR_B_PWM_PIN, 256 + speedB);
    digitalWrite(MOTOR_B_DIRECTION_PIN, HIGH);
  }
}

// ------------ PID runs independently from OLED / ToF I2C traffic ------------
void controlTask(void *pvParameters) {
  (void)pvParameters;
  TickType_t lastWake = xTaskGetTickCount();
  const TickType_t periodTicks = pdMS_TO_TICKS(PID_INTERVAL_MS);
  int64_t prevCountA = 0, prevCountB = 0;
  bool wasEnabled = false;

  for (;;) {
    bool enabled;
    portENTER_CRITICAL(&stateMux);
    enabled = motorsEnabled;
    setpointA = requestedA;
    setpointB = requestedB;
    portEXIT_CRITICAL(&stateMux);

    const int64_t countA = encoderA.getCount();
    const int64_t countB = encoderB.getCount();
    inputA = (double)(countA - prevCountA);
    inputB = (double)(countB - prevCountB);
    prevCountA = countA;
    prevCountB = countB;

    if (enabled) {
      // Reset accumulated PID terms when re-enabling after STOP.
      if (!wasEnabled) {
        controllerA.reset();
        controllerB.reset();
      }
      controllerA.compute();
      controllerB.compute();
      motors((int)outputA, (int)outputB);
    } else {
      // STOP bypasses the speed PID, so it does not try to reverse/brake.
      if (wasEnabled) {
        controllerA.reset();
        controllerB.reset();
      }
      outputA = 0;
      outputB = 0;
      motors(0, 0);
    }
    wasEnabled = enabled;

    portENTER_CRITICAL(&stateMux);
    measuredA = inputA;
    measuredB = inputB;
    portEXIT_CRITICAL(&stateMux);

    vTaskDelayUntil(&lastWake, periodTicks);
  }
}

// ------------ Distance sensors ------------
void initSensors() {
  // Hold all 3 in reset so only one answers at the factory address (0x29).
  for (int k = 0; k < 3; ++k) {
    pinMode(XSHUT_PINS[k], OUTPUT);
    digitalWrite(XSHUT_PINS[k], LOW);
  }
  delay(10);

  for (int k = 0; k < 3; ++k) {
    digitalWrite(XSHUT_PINS[k], HIGH);
    delay(10);

    sensors[k].setTimeout(100);
    if (!sensors[k].init()) {
      Serial.printf("ToF %d init FAILED (XSHUT GPIO %d)\n", k + 1, XSHUT_PINS[k]);
      // Leave the failed sensor off, avoiding conflicts at address 0x29.
      digitalWrite(XSHUT_PINS[k], LOW);
      continue;
    }

    sensors[k].setAddress(TOF_ADDRESSES[k]);
    sensorOK[k] = true;
    Serial.printf("ToF %d initialized at 0x%02X\n", k + 1, TOF_ADDRESSES[k]);
  }

  // Start after address assignment (same 50-ms period as working demo).
  for (int k = 0; k < 3; ++k) {
    if (sensorOK[k]) sensors[k].startContinuous(TOF_INTERVAL_MS);
  }
}

void pollSensors() {
  for (int k = 0; k < 3; ++k) {
    if (sensorOK[k] && sensors[k].dataReady()) {
      distanceMm[k] = sensors[k].read(false); // Never wait for a new sample.
      haveDistance[k] = true;
      lastDistanceMs[k] = millis();
    }
  }
}

bool distanceFresh(int k, uint32_t now) {
  return sensorOK[k] && haveDistance[k] &&
         (uint32_t)(now - lastDistanceMs[k]) <= DISTANCE_STALE_MS;
}

void printDistanceOLED(int k, uint32_t now) {
  if (distanceFresh(k, now)) display.print(distanceMm[k]);
  else display.print("---");
}

void printDistanceSerial(int k, uint32_t now) {
  if (distanceFresh(k, now)) Serial.print(distanceMm[k]);
  else Serial.print("---");
}

// ------------ Battery / display / telemetry ------------
void updateBattery() {
  const float adcVoltage = (analogRead(BATTERY_PIN) / ADC_MAX_VALUE) * ADC_LOGIC_LEVEL_V;
  batteryVoltage = adcVoltage * BATTERY_VOLTAGE_DIVIDER_FACTOR;
  digitalWrite(LOW_BATTERY_LED_PIN,
               batteryVoltage < LOW_BATTERY_THRESHOLD_V ? HIGH : LOW);
}

void readMotorState(double &a, double &b, bool &enabled) {
  portENTER_CRITICAL(&stateMux);
  a = measuredA;
  b = measuredB;
  enabled = motorsEnabled;
  portEXIT_CRITICAL(&stateMux);
}

void updateDisplay(uint32_t now) {
  if (!oledOK) return;

  double actualA, actualB;
  bool enabled;
  readMotorState(actualA, actualB, enabled);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);

  display.setCursor(0, 0);
  display.print("ENC SPEED ticks/50ms");

  display.setCursor(0, 11);
  display.print("A:"); display.print((long)actualA);
  display.print("  B:"); display.print((long)actualB);

  display.drawFastHLine(0, 22, 128, SH110X_WHITE);
  display.setCursor(0, 26);
  display.print("DISTANCE (mm)");

  display.setCursor(0, 37);
  display.print("L:"); printDistanceOLED(0, now);
  display.print("  F:"); printDistanceOLED(1, now);

  display.setCursor(0, 47);
  display.print("R:"); printDistanceOLED(2, now);

  display.setCursor(0, 56);
  display.print(enabled ? "PID:RUN " : "PID:STOP");
  display.print(" Bat:");
  display.print(batteryVoltage, 1);

  display.display();
}

void printTelemetry(uint32_t now) {
  double actualA, actualB;
  bool enabled;
  readMotorState(actualA, actualB, enabled);

  Serial.print(enabled ? "RUN " : "STOP ");
  Serial.print("| A:"); Serial.print(actualA, 0);
  Serial.print(" B:"); Serial.print(actualB, 0);
  Serial.print(" ticks/50ms | Left:"); printDistanceSerial(0, now);
  Serial.print(" Front:"); printDistanceSerial(1, now);
  Serial.print(" Right:"); printDistanceSerial(2, now);
  Serial.println(" mm");
}

// ------------ Non-blocking serial command parser ------------
bool parseNumber(const char *text, double &value) {
  char *end = nullptr;
  value = strtod(text, &end);
  if (end == text || !isfinite(value)) return false;
  while (*end && isspace((unsigned char)*end)) ++end;
  return *end == '\0';
}

void applyTargets(bool changeA, double userA, bool changeB, double userB) {
  portENTER_CRITICAL(&stateMux);
  // This sign inversion is from your ORIGINAL motor sketch.
  if (changeA) requestedA = -userA;
  if (changeB) requestedB = -userB;
  motorsEnabled = true;
  portEXIT_CRITICAL(&stateMux);

  Serial.print("Targets updated (user sign): ");
  if (changeA) { Serial.print("A="); Serial.print(userA); Serial.print(" "); }
  if (changeB) { Serial.print("B="); Serial.print(userB); }
  Serial.println();
}

void processCommand(char *cmd) {
  while (*cmd && isspace((unsigned char)*cmd)) ++cmd;
  if (!*cmd) return;

  if (strcasecmp(cmd, "S") == 0 || strcasecmp(cmd, "STOP") == 0) {
    portENTER_CRITICAL(&stateMux);
    motorsEnabled = false;
    requestedA = requestedB = 0;
    portEXIT_CRITICAL(&stateMux);
    Serial.println("STOP requested: motors off at next 50-ms PID tick.");
    return;
  }

  if (strcmp(cmd, "?") == 0 || strcasecmp(cmd, "HELP") == 0) {
    Serial.println("A:<ticks> | B:<ticks> | M:<A>,<B> | STOP | ?");
    Serial.println("Ticks are encoder counts per 50 ms; send a newline.");
    return;
  }

  if (toupper((unsigned char)cmd[0]) == 'A' && cmd[1] == ':') {
    double a;
    if (parseNumber(cmd + 2, a)) { applyTargets(true, a, false, 0); return; }
  } else if (toupper((unsigned char)cmd[0]) == 'B' && cmd[1] == ':') {
    double b;
    if (parseNumber(cmd + 2, b)) { applyTargets(false, 0, true, b); return; }
  } else if (toupper((unsigned char)cmd[0]) == 'M' && cmd[1] == ':') {
    char *comma = strchr(cmd + 2, ',');
    if (comma) {
      *comma = '\0';
      double a, b;
      if (parseNumber(cmd + 2, a) && parseNumber(comma + 1, b)) {
        applyTargets(true, a, true, b);
        return;
      }
    }
  }
  Serial.println("Invalid command. Send ? for help.");
}

void handleSerial() {
  static char line[64];
  static size_t length = 0;
  static bool discarding = false;

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (!discarding && length > 0) {
        line[length] = '\0';
        processCommand(line);
      }
      length = 0;
      discarding = false;
    } else if (!discarding) {
      if (length < sizeof(line) - 1) line[length++] = c;
      else {
        length = 0;
        discarding = true;
        Serial.println("Command too long; ignoring until newline.");
      }
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(MOTOR_A_DIRECTION_PIN, OUTPUT);
  pinMode(MOTOR_A_PWM_PIN, OUTPUT);
  pinMode(MOTOR_B_DIRECTION_PIN, OUTPUT);
  pinMode(MOTOR_B_PWM_PIN, OUTPUT);
  motors(0, 0);

  pinMode(LOW_BATTERY_LED_PIN, OUTPUT);
  digitalWrite(LOW_BATTERY_LED_PIN, LOW);

  ESP32Encoder::useInternalWeakPullResistors = puType::up;
  encoderA.attachFullQuad(MOT_A_ENCODER_A, MOT_A_ENCODER_B);
  encoderB.attachFullQuad(MOT_B_ENCODER_A, MOT_B_ENCODER_B);
  encoderA.clearCount();
  encoderB.clearCount();

  controllerA.begin(&inputA, &outputA, &setpointA, p, i, d);
  controllerB.begin(&inputB, &outputB, &setpointB, p, i, d);
  controllerA.setOutputLimits(-120, 120);
  controllerB.setOutputLimits(-120, 120);
  controllerA.start();
  controllerB.start();

  Wire.begin(I2C_SDA, I2C_SCL);
  oledOK = display.begin(0x3C, true);
  if (oledOK) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(0, 0);
    display.println("Initializing robot...");
    display.display();
  } else {
    Serial.println("WARNING: SH1106 OLED init failed; continuing without display.");
  }

  initSensors();
  updateBattery();

  BaseType_t taskResult = xTaskCreatePinnedToCore(
      controlTask, "PID_Task", 4096, nullptr, 1, nullptr, 1);
  if (taskResult != pdPASS) {
    Serial.println("ERROR: Could not create PID task. Motors stay stopped.");
  }

  Serial.println("Robot initialized. Motors are STOPPED.");
  Serial.println("Commands: A:20 | B:20 | M:20,20 | STOP | ?");
}

void loop() {
  static uint32_t lastOled = 0;
  static uint32_t lastSerial = 0;
  static uint32_t lastBattery = 0;

  handleSerial();
  pollSensors();

  uint32_t now = millis();
  if ((uint32_t)(now - lastBattery) >= BATTERY_INTERVAL_MS) {
    lastBattery = now;
    updateBattery();
    if (batteryVoltage < LOW_BATTERY_THRESHOLD_V) {
      Serial.println("WARNING: LOW BATTERY!");
    }
  }

  if ((uint32_t)(now - lastOled) >= OLED_INTERVAL_MS) {
    lastOled = now;
    updateDisplay(now);
  }

  if ((uint32_t)(now - lastSerial) >= SERIAL_INTERVAL_MS) {
    lastSerial = now;
    printTelemetry(now);
  }

  delay(1); // Yield to FreeRTOS/other Arduino tasks.
}
