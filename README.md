# firefighter_car

ESP32 firefighting and obstacle-avoidance car using an L298N motor driver, HC-SR04 ultrasonic sensor, servo scanner, analog flame sensor, buzzer, and a water pump.

## Main sketch

[ObstacleCarWithPump/ObstacleCarWithPump.ino](ObstacleCarWithPump/ObstacleCarWithPump.ino)

## Pin configuration

| Component | ESP32 pin |
|---|---:|
| L298N ENA | 25 |
| L298N ENB | 18 |
| L298N IN1 | 14 |
| L298N IN2 | 23 |
| L298N IN3 | 21 |
| L298N IN4 | 19 |
| HC-SR04 TRIG | 33 |
| HC-SR04 ECHO | 32 |
| Servo signal | 2 |
| Buzzer | 26 |
| Flame sensor AO | 15 |
| Pump transistor control | 27 |

## Pump wiring with an NPN transistor

The ESP32 does not power the pump directly. Use the NPN transistor as a low-side switch:

1. Pump positive wire → positive pump supply.
2. Pump negative wire → transistor collector.
3. Transistor emitter → ESP32/common ground.
4. GPIO 27 → 330 ohm resistor → transistor base.
5. ESP32 GND, pump-supply negative, and the transistor emitter must share the same common ground.

The pump supply voltage must match the pump rating. Do not connect the pump directly to GPIO 27. A flyback diode across a DC pump is strongly recommended: diode cathode/striped side to pump positive, anode to pump negative.

The code turns GPIO 27 HIGH when the flame sensor reading is less than or equal to 1000, which activates the pump and buzzer and stops the car.

<img width="900" height="1600" alt="image" src="https://github.com/user-attachments/assets/eee80d38-e8af-4c44-b630-74cdacf29d27" />

