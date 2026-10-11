/*
 * care_massage_cat - Intelligent Cat Mood Detector & Soothing Massager
 * Target Board: Seeed Studio XIAO ESP32-C3
 * Sensors: GY-521 (MPU-6050 Accelerometer / Gyroscope via I2C)
 * Actuators: Dual Coin Vibration Motors driven via 2N2222 NPN transistors
 * Author: Debanjan Biswas (partofcosmos-site)
 */

#include <Wire.h>

// --- Pin Definitions for Seeed Studio XIAO ESP32-C3 ---
#define SDA_PIN 6            // D4 / GPIO6
#define SCL_PIN 7            // D5 / GPIO7
#define MOTOR_PIN_L 2        // D0 / GPIO2 (Left Massager)
#define MOTOR_PIN_R 3        // D1 / GPIO3 (Right Massager)
#define BUTTON_PIN 4         // D2 / GPIO4 (Mode Toggle Button)
#define LED_INDICATOR 8      // Built-in LED on XIAO ESP32C3

// --- MPU-6050 Registers & Configuration ---
const uint8_t MPU6050_ADDR = 0x68;
const uint8_t REG_PWR_MGMT_1 = 0x6B;
const uint8_t REG_ACCEL_XOUT_H = 0x3B;

// --- State Machine Enums ---
enum CatState {
  CAT_RESTING,     // Low motion: cat is sleeping or resting
  CAT_PURRING,     // Gentle vibration detected: soothing purr sync
  CAT_PLAYFUL,     // High erratic motion: cat is jumping or playing
  CAT_MANUAL_MASSAGE // Manual massage mode via button
};

CatState currentState = CAT_RESTING;

// Timing & Filtering Variables
unsigned long lastSensorRead = 0;
const unsigned long SENSOR_INTERVAL_MS = 50; // 20 Hz sample rate
unsigned long stateChangeTimer = 0;

int16_t rawAx, rawAy, rawAz;
float accelMagnitude = 1.0;
float filteredMagnitude = 1.0;
const float ALPHA = 0.2; // Low-pass filter weight

// Button Debounce
int lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_DELAY_MS = 50;

// Function Prototypes
void initMPU6050();
void readAccelerometer(int16_t &ax, int16_t &ay, int16_t &az);
void updateCatState(float magnitude);
void driveMassagers(CatState state);

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("[care_massage_cat] System Initializing...");

  // Pin Modes
  pinMode(MOTOR_PIN_L, OUTPUT);
  pinMode(MOTOR_PIN_R, OUTPUT);
  pinMode(LED_INDICATOR, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(MOTOR_PIN_L, LOW);
  digitalWrite(MOTOR_PIN_R, LOW);
  digitalWrite(LED_INDICATOR, HIGH); // Active LOW on XIAO

  // I2C Bringup
  Wire.begin(SDA_PIN, SCL_PIN, 400000);
  initMPU6050();

  Serial.println("[care_massage_cat] Setup Complete. Monitoring Cat Mood.");
}

void loop() {
  unsigned long now = millis();

  // 1. Button Handling (Manual Override)
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastButtonState) {
    lastDebounceTime = now;
  }
  if ((now - lastDebounceTime) > DEBOUNCE_DELAY_MS) {
    if (reading == LOW && lastButtonState == HIGH) {
      if (currentState == CAT_MANUAL_MASSAGE) {
        currentState = CAT_RESTING;
        Serial.println("[Mode] Switched back to Auto Detection.");
      } else {
        currentState = CAT_MANUAL_MASSAGE;
        stateChangeTimer = now;
        Serial.println("[Mode] Manual Soothing Massage Activated!");
      }
    }
  }
  lastButtonState = reading;

  // 2. Periodic Sensor Sampling & Filtering
  if (now - lastSensorRead >= SENSOR_INTERVAL_MS) {
    lastSensorRead = now;

    readAccelerometer(rawAx, rawAy, rawAz);

    // Convert raw values (at +/- 2g range, 16384 LSB/g) to g-force
    float ax_g = (float)rawAx / 16384.0f;
    float ay_g = (float)rawAy / 16384.0f;
    float az_g = (float)rawAz / 16384.0f;

    // Calculate normalized acceleration vector length
    accelMagnitude = sqrt(ax_g * ax_g + ay_g * ay_g + az_g * az_g);
    filteredMagnitude = (ALPHA * accelMagnitude) + ((1.0f - ALPHA) * filteredMagnitude);

    if (currentState != CAT_MANUAL_MASSAGE) {
      updateCatState(filteredMagnitude);
    }

    driveMassagers(currentState);
  }
}

void initMPU6050() {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(REG_PWR_MGMT_1);
  Wire.write(0x00); // Wake up MPU6050 by clearing sleep bit
  uint8_t err = Wire.endTransmission();

  if (err == 0) {
    Serial.println("[MPU-6050] Sensor connected and active (0x68).");
  } else {
    Serial.print("[MPU-6050] Error connecting to sensor! Code: ");
    Serial.println(err);
  }
}

void readAccelerometer(int16_t &ax, int16_t &ay, int16_t &az) {
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(REG_ACCEL_XOUT_H);
  Wire.endTransmission(false); // Repeated start

  Wire.requestFrom((uint8_t)MPU6050_ADDR, (uint8_t)6, (uint8_t)true);
  if (Wire.available() >= 6) {
    ax = (Wire.read() << 8) | Wire.read();
    ay = (Wire.read() << 8) | Wire.read();
    az = (Wire.read() << 8) | Wire.read();
  }
}

void updateCatState(float magnitude) {
  float delta = abs(magnitude - 1.0f); // 1.0g is resting gravity

  if (delta > 0.45f) {
    // Large acceleration shift -> Playful / jumping
    currentState = CAT_PLAYFUL;
  } else if (delta > 0.12f && delta <= 0.45f) {
    // Mild rhythmic vibration -> Purring / kneeding
    currentState = CAT_PURRING;
  } else {
    // Flat 1g baseline -> Resting / Sleeping
    currentState = CAT_RESTING;
  }
}

void driveMassagers(CatState state) {
  unsigned long t = millis();

  switch (state) {
    case CAT_RESTING:
      // Motors OFF to let the cat rest quietly
      digitalWrite(MOTOR_PIN_L, LOW);
      digitalWrite(MOTOR_PIN_R, LOW);
      digitalWrite(LED_INDICATOR, HIGH); // LED OFF
      break;

    case CAT_PURRING:
      // Gentle harmonic pulse (mimics calming rhythmic purring)
      if ((t % 600) < 150) {
        analogWrite(MOTOR_PIN_L, 110);
        analogWrite(MOTOR_PIN_R, 90);
        digitalWrite(LED_INDICATOR, LOW);
      } else {
        digitalWrite(MOTOR_PIN_L, LOW);
        digitalWrite(MOTOR_PIN_R, LOW);
        digitalWrite(LED_INDICATOR, HIGH);
      }
      break;

    case CAT_PLAYFUL:
      // Alternating burst pattern to stimulate pet curiosity
      if ((t % 300) < 150) {
        analogWrite(MOTOR_PIN_L, 220);
        digitalWrite(MOTOR_PIN_R, LOW);
      } else {
        digitalWrite(MOTOR_PIN_L, LOW);
        analogWrite(MOTOR_PIN_R, 220);
      }
      digitalWrite(LED_INDICATOR, (t % 200 < 100) ? LOW : HIGH);
      break;

    case CAT_MANUAL_MASSAGE:
      // Soothing continuous therapeutic vibration
      analogWrite(MOTOR_PIN_L, 160);
      analogWrite(MOTOR_PIN_R, 160);
      digitalWrite(LED_INDICATOR, LOW);
      break;
  }
}
