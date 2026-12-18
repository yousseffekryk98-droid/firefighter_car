#include <BluetoothSerial.h>
#include <ESP32Servo.h>

// Bluetooth Classic SPP device name: ESP32-Car
// Commands: F forward, B backward, L left, R right, S stop.
// Repeat movement commands every 100–250 ms while holding a button.

#define ENA 25
#define ENB 18
#define IN1 14
#define IN2 23
#define IN3 21
#define IN4 19
#define SERVO_PIN 2
#define BUZZER 26
#define FLAME_PIN 15
#define PUMP_PIN 27

constexpr int motorChannelA = 4;
constexpr int motorChannelB = 5;
constexpr int motorPwmHz = 1000;
constexpr int motorPwmBits = 8;
constexpr int SPEED_A = 150;
constexpr int SPEED_B = 150;
constexpr int TURN_SPEED = 150;
constexpr int REVERSE_SPEED = 130;
constexpr int flameOnThreshold = 1000;
constexpr int flameOffThreshold = 1500;
constexpr unsigned long commandTimeoutMs = 500;

BluetoothSerial bluetooth;
Servo radar;
bool flameDetected = false;
bool driveReady = false;
char activeCommand = 'S';
unsigned long lastCommandAt = 0;

void updateFlameAlarm() {
  const int reading = analogRead(FLAME_PIN);
  const bool detected = flameDetected
      ? reading < flameOffThreshold
      : reading <= flameOnThreshold;

  if (detected != flameDetected) {
    flameDetected = detected;
    digitalWrite(BUZZER, flameDetected ? HIGH : LOW);
    digitalWrite(PUMP_PIN, flameDetected ? HIGH : LOW);
    Serial.print(flameDetected ? "FLAME DETECTED | AO: " : "FLAME CLEARED | AO: ");
    Serial.println(reading);
  }
}

void stopCar() {
  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveForward() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, SPEED_A);
  ledcWrite(ENB, SPEED_B);
}

void moveBackward() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, REVERSE_SPEED);
  ledcWrite(ENB, REVERSE_SPEED);
}

void turnLeft() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, TURN_SPEED);
  ledcWrite(ENB, TURN_SPEED);
}

void turnRight() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, TURN_SPEED);
  ledcWrite(ENB, TURN_SPEED);
}

void handleCommand(int input) {
  if (input >= 'a' && input <= 'z') {
    input -= 'a' - 'A';
  }

  switch (input) {
    case 'F': case 'B': case 'L': case 'R': case 'S':
      break;
    default:
      return;
  }

  lastCommandAt = millis();
  if (input == activeCommand) {
    return;
  }

  stopCar();
  activeCommand = input;
  switch (activeCommand) {
    case 'F': moveForward(); break;
    case 'B': moveBackward(); break;
    case 'L': turnLeft(); break;
    case 'R': turnRight(); break;
  }
}

void setup() {
  Serial.begin(115200);

  for (int pin : {ENA, ENB, IN1, IN2, IN3, IN4, BUZZER, PUMP_PIN}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  const bool motorAReady = ledcAttachChannel(ENA, motorPwmHz, motorPwmBits, motorChannelA);
  const bool motorBReady = ledcAttachChannel(ENB, motorPwmHz, motorPwmBits, motorChannelB);
  stopCar();

  radar.setPeriodHertz(50);
  radar.attach(SERVO_PIN, 500, 2400);
  radar.write(90);

  analogReadResolution(12);
  analogSetPinAttenuation(FLAME_PIN, ADC_11db);

  const bool bluetoothReady = bluetooth.begin("ESP32-Car");
  driveReady = motorAReady && motorBReady && bluetoothReady;
  Serial.println(driveReady ? "ESP32-Car ready" : "Setup failed: motors stopped");
}

void loop() {
  updateFlameAlarm();

  if (driveReady && bluetooth.hasClient()) {
    // Limit each batch so incoming data cannot starve the flame check.
    for (int i = 0; i < 16 && bluetooth.hasClient() && bluetooth.available(); ++i) {
      handleCommand(bluetooth.read());
    }
    if (activeCommand != 'S' && millis() - lastCommandAt >= commandTimeoutMs) {
      stopCar();
      activeCommand = 'S';
    }
  } else {
    if (activeCommand != 'S') {
      stopCar();
      activeCommand = 'S';
    }
    for (int i = 0; i < 16 && bluetooth.available(); ++i) {
      bluetooth.read();
    }
  }
  delay(5);
}
