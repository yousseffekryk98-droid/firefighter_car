constexpr int flamePin = 15;
constexpr int motorPins[] = {25, 18, 14, 23, 21, 19};

void setup() {
  for (int pin : motorPins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(flamePin, ADC_11db);
}

void loop() {
  Serial.print("Flame AO raw = ");
  Serial.println(analogRead(flamePin));
  delay(250);
}

