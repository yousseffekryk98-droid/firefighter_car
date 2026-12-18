#include <ESP32Servo.h>
#include <esp_system.h>

// Motor driver
#define ENA 25
#define ENB 18
#define IN1 14
#define IN2 23
#define IN3 21
#define IN4 19

// Leave the servo library's default LEDC channel and timer free.
constexpr int motorChannelA = 4;
constexpr int motorChannelB = 5;
constexpr int motorPwmHz = 1000;
constexpr int motorPwmBits = 8;

// Ultrasonic, servo, flame sensor and buzzer
#define TRIG 33
#define ECHO 32
#define SERVO_PIN 2
#define BUZZER 26
#define FLAME_PIN 15

// Settings
#define SPEED_A 150
#define SPEED_B 150
#define TURN_SPEED 150
#define REVERSE_SPEED 130

#define SAFE_DISTANCE 30
#define TURN_TIME 450
#define REVERSE_TIME 300
constexpr float equalToleranceCm = 8.0;
constexpr int rightScanAngle = 55;
constexpr int leftScanAngle = 165;

constexpr int flameOnThreshold = 1000;
constexpr int flameOffThreshold = 1500;
bool flameDetected = false;

Servo radar;

int reverseAttempts = 0;

// ========================
// Flame alarm
// ========================

void updateFlameAlarm() {
  const int reading = analogRead(FLAME_PIN);
  const bool detected = flameDetected
      ? reading < flameOffThreshold
      : reading <= flameOnThreshold;

  if (detected != flameDetected) {
    flameDetected = detected;
    digitalWrite(BUZZER, flameDetected ? HIGH : LOW);
    Serial.print(flameDetected ? "FLAME DETECTED | AO: " : "FLAME CLEARED | AO: ");
    Serial.println(reading);
  }
}

void delayWithFlameMonitoring(unsigned long duration) {
  const unsigned long started = millis();
  while (millis() - started < duration) {
    updateFlameAlarm();
    const unsigned long elapsed = millis() - started;
    if (elapsed >= duration) {
      break;
    }
    delay(min(20UL, duration - elapsed));
  }
}

// ========================
// Stop motors
// ========================

void stopCar() {
  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ========================
// Forward
// ========================

void moveForward() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, SPEED_A);
  ledcWrite(ENB, SPEED_B);
}

// ========================
// Backward
// ========================

void moveBackward() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, REVERSE_SPEED);
  ledcWrite(ENB, REVERSE_SPEED);
}

// ========================
// Turn left
// ========================

void turnLeft() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, TURN_SPEED);
  ledcWrite(ENB, TURN_SPEED);
}

// ========================
// Turn right
// ========================

void turnRight() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, TURN_SPEED);
  ledcWrite(ENB, TURN_SPEED);
}

// ========================
// Ultrasonic
// ========================

float getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long duration =
      pulseIn(ECHO, HIGH, 30000);

  if (duration == 0)
    return -1;

  return duration * 0.0343 / 2.0;
}

// ========================
// Servo scanning
// ========================

float scan(int angle) {
  radar.write(angle);
  delayWithFlameMonitoring(600);

  float distance = getDistance();

  Serial.print("Angle: ");
  Serial.print(angle);
  Serial.print(" | Distance: ");
  Serial.println(distance);

  return distance;
}

// ========================
// Obstacle avoidance
// ========================

void avoidObstacle(float front) {
  stopCar();

  Serial.println("OBSTACLE DETECTED");

  radar.write(90);
  delayWithFlameMonitoring(600);

  const float right = scan(rightScanAngle);
  const float left = scan(leftScanAngle);

  radar.write(90);
  delayWithFlameMonitoring(600);

  Serial.print("Front: ");
  Serial.println(front);

  Serial.print("Left: ");
  Serial.println(left);

  Serial.print("Right: ");
  Serial.println(right);

  bool valid = front > 0 &&
               left > 0 &&
               right > 0;

  const float nearest = min(front, min(left, right));
  const float farthest = max(front, max(left, right));
  const bool readingsClose = valid && farthest - nearest <= equalToleranceCm;

  bool allBlocked = valid &&
      front <= SAFE_DISTANCE &&
      left <= SAFE_DISTANCE &&
      right <= SAFE_DISTANCE;

  // Reverse if trapped
  if (readingsClose || allBlocked) {

    if (reverseAttempts >= 1) {
      stopCar();

      Serial.println("STOP: STILL TRAPPED");
      return;
    }

    reverseAttempts++;

    Serial.println(readingsClose
        ? "MOVING BACKWARD: THREE DISTANCES CLOSE"
        : "MOVING BACKWARD: ALL DIRECTIONS BLOCKED");

    moveBackward();
    delayWithFlameMonitoring(REVERSE_TIME);

    stopCar();

    delayWithFlameMonitoring(200);
    return;
  }

  bool leftClear = left > SAFE_DISTANCE;
  bool rightClear = right > SAFE_DISTANCE;

  if (!leftClear && !rightClear) {
    stopCar();

    Serial.println("NO VALID CLEAR PATH");
    return;
  }

  // A clear turn ends the current trapped encounter.
  reverseAttempts = 0;

  // Choose clearer direction
  if (leftClear &&
      (!rightClear || left > right)) {

    Serial.println("TURNING LEFT");
    turnLeft();

  } else {

    Serial.println("TURNING RIGHT");
    turnRight();
  }

  delayWithFlameMonitoring(TURN_TIME);

  stopCar();

  delayWithFlameMonitoring(200);
}

// ========================
// Setup
// ========================

void setup() {
  Serial.begin(115200);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);
  const bool motorAReady = ledcAttachChannel(ENA, motorPwmHz, motorPwmBits, motorChannelA);
  const bool motorBReady = ledcAttachChannel(ENB, motorPwmHz, motorPwmBits, motorChannelB);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  analogReadResolution(12);
  analogSetPinAttenuation(FLAME_PIN, ADC_11db);
  updateFlameAlarm();

  stopCar();

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  digitalWrite(TRIG, LOW);

  Serial.println("ESP32 STARTED");

  Serial.print("Reset reason: ");
  Serial.println((int)esp_reset_reason());

  // Servo setup
  radar.setPeriodHertz(50);
  radar.attach(SERVO_PIN, 500, 2400);
  radar.write(90);
  const uint32_t servoPwmHz = ledcReadFreq(SERVO_PIN);
  Serial.printf("SERVO PWM: %lu Hz\n", static_cast<unsigned long>(servoPwmHz));

  if (!motorAReady || !motorBReady || servoPwmHz != 50) {
    Serial.println("PWM SETUP FAILED: MOTORS STOPPED");
    for (;;) {
      delayWithFlameMonitoring(100);
    }
  }

  delayWithFlameMonitoring(1000);

  delayWithFlameMonitoring(500);

  Serial.println("AUTONOMOUS CAR READY");
}

// ========================
// Main loop
// ========================

void loop() {
  updateFlameAlarm();

  float distance = getDistance();

  Serial.print("Uptime: ");
  Serial.print(millis() / 1000);

  Serial.print(" | Front: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance <= 0) {

    stopCar();

    Serial.println("NO ULTRASONIC SIGNAL");

  } else if (distance <= SAFE_DISTANCE) {

    avoidObstacle(distance);

  } else {

    reverseAttempts = 0;

    moveForward();
    Serial.println("MOVING FORWARD");
  }

  delayWithFlameMonitoring(80);
}