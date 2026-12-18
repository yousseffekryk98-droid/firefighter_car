#include <ESP32Servo.h>

// Motor driver
#define ENA 25
#define ENB 18
#define IN1 14
#define IN2 23
#define IN3 21
#define IN4 19

// Sensors and outputs
#define TRIG 33
#define ECHO 32
#define SERVO_PIN 2
#define BUZZER 26
#define FLAME_PIN 15
#define PUMP_PIN 27

Servo myservo;

bool reversed = false;

// Stop car
void stopCar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// Flame detection
bool checkFlame() {
  bool flameDetected = analogRead(FLAME_PIN) <= 1000;

  digitalWrite(BUZZER, flameDetected);
  digitalWrite(PUMP_PIN, flameDetected);

  if (flameDetected) {
    stopCar();
    Serial.println("FIRE DETECTED!");
  }

  return flameDetected;
}

// Move forward
void moveForward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, 150);
  analogWrite(ENB, 150);
}

// Move backward
void moveBackward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, 130);
  analogWrite(ENB, 130);
}

// Turn left
void turnLeft() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, 150);
  analogWrite(ENB, 150);
}

// Turn right
void turnRight() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, 150);
  analogWrite(ENB, 150);
}

// Ultrasonic sensor
float getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  return pulseIn(ECHO, HIGH, 30000) / 58.3;
}

// Servo scanning
float scan(int angle) {
  myservo.write(angle);

  delay(600);

  if (checkFlame()) {
    return 0;
  }

  return getDistance();
}

// Obstacle avoidance
void avoidObstacle() {
  stopCar();

  Serial.println("Obstacle detected!");

  float right = scan(55);
  if (checkFlame()) return;

  float left = scan(165);
  if (checkFlame()) return;

  myservo.write(90);

  delay(600);
  if (checkFlame()) return;

  // All directions blocked
  if (left > 0 && left <= 30 &&
      right > 0 && right <= 30) {

    if (reversed) return;

    reversed = true;

    moveBackward();
    delay(300);

    stopCar();
    if (checkFlame()) return;

    delay(200);

    return;
  }

  // No clear direction
  if (left <= 30 && right <= 30) {
    return;
  }

  reversed = false;

  // Choose the clearer direction
  if (left > 30 && left > right) {
    turnLeft();
  }
  else {
    turnRight();
  }

  delay(450);

  stopCar();
  if (checkFlame()) return;

  delay(200);
}

// Setup
void setup() {
  Serial.begin(115200);

  // Motor driver
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopCar();

  // Sensors and outputs
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(FLAME_PIN, INPUT);

  digitalWrite(TRIG, LOW);
  digitalWrite(BUZZER, LOW);
  digitalWrite(PUMP_PIN, LOW);

  // Servo setup
  myservo.attach(SERVO_PIN);
  myservo.write(90);

  delay(1000);
}

// Main loop
void loop() {
  // Fire detection
  if (checkFlame()) {
    myservo.write(90);
    delay(20);
    return;
  }

  float distance = getDistance();

  if (checkFlame()) return;

  Serial.print("Distance: ");
  Serial.println(distance);

  // Invalid distance
  if (distance <= 0) {
    stopCar();
  }

  // Obstacle detected
  else if (distance <= 30) {
    avoidObstacle();
  }

  // Clear road
  else {
    reversed = false;
    moveForward();
  }

  delay(80);
}
