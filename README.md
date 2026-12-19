# Zig Zag Zealots

## Project Overview

Zig Zag Zealots is an ESP32-based autonomous light-seeking
robot inspired by the run-and-tumble movement of bacteria.

The robot uses an LDR sensor to detect changes in light
intensity and an ultrasonic sensor to detect and avoid
obstacles. A Wi-Fi dashboard allows users to control the
robot and monitor its behaviour in real time.

## Features

- Autonomous light-seeking movement
- Bacteria-inspired run-and-tumble algorithm
- Ultrasonic obstacle detection and avoidance
- Real-time light intensity monitoring
- Wireless START and STOP controls
- Live obstacle distance monitoring
- ESP32-hosted web dashboard
- No external server required

## Hardware Requirements

- ESP32 DevKit
- L298N motor driver
- Two DC geared motors
- LDR sensor module
- HC-SR04 ultrasonic sensor
- Six 220 ohm resistors
- Breadboard
- Jumper wires
- Motor battery supply
- USB power bank
- Two-wheel robot chassis

## Software Requirements

- Arduino IDE
- ESP32 board package
- Web browser

## Pin Configuration

| Component | Pin | ESP32 Connection |
|---|---|---|
| L298N | ENA | GPIO25 |
| L298N | IN1 | GPIO26 |
| L298N | IN2 | GPIO27 |
| L298N | IN3 | GPIO33 |
| L298N | IN4 | GPIO32 |
| L298N | ENB | GPIO13 |
| LDR | AO | GPIO34 |
| LDR | VCC | 3.3V |
| LDR | GND | GND |
| HC-SR04 | TRIG | GPIO18 |
| HC-SR04 | ECHO | GPIO19 through voltage divider |
| HC-SR04 | VCC | 5V |
| HC-SR04 | GND | GND |

All components must share a common ground.

The ultrasonic ECHO pin requires a voltage divider to
reduce its output voltage before connecting to the ESP32.

## Working Principle

The robot continuously measures light intensity using
the LDR sensor and compares the current reading with
the previous reading.

| Condition | Robot Action |
|---|---|
| Light intensity increases | Continue moving forward |
| Light intensity decreases | Randomly change direction |
| Constant intensity for 3 seconds | Randomly change direction |
| Obstacle within 5 cm | Stop, reverse and tumble |
| Obstacle cleared | Resume light seeking |
| STOP command received | Stop both motors |

The robot continues exploring even when maximum light
intensity is reached.

## Obstacle Avoidance

The HC-SR04 ultrasonic sensor continuously measures
the distance between the robot and frontal obstacles.

When an obstacle is detected within 5 cm, the robot:

1. Stops for 100 milliseconds.
2. Reverses for 400 milliseconds.
3. Randomly turns left or right.
4. Checks for obstacles again.
5. Resumes light seeking when no obstacle is detected.

Obstacle avoidance takes priority over normal
light-seeking movement.

## Wi-Fi Dashboard

The ESP32 creates its own Wi-Fi access point and hosts
a web dashboard.

| Parameter | Value |
|---|---|
| Wi-Fi Name | LightSeekingRobot |
| Password | robot1234 |
| Dashboard IP | 192.168.4.1 |

The dashboard displays:

- Robot running status
- Current light intensity
- Change in light intensity
- Obstacle distance
- Obstacle detection status
- Current robot action
- START and STOP buttons

## System Parameters

| Parameter | Value |
|---|---|
| LDR sampling interval | 500 ms |
| Ultrasonic sampling interval | Approximately 100 ms |
| Dashboard refresh interval | 500 ms |
| Motor PWM frequency | 1000 Hz |
| Motor PWM value | 200 out of 255 |
| Obstacle detection threshold | 5 cm |
| Constant light duration | 3 seconds |
| Random tumble duration | 250–900 ms |

## Installation and Execution

1. Clone or download this repository.
2. Open zig_zag_zealots.ino in Arduino IDE.
3. Install the ESP32 board package.
4. Select the appropriate ESP32 board and COM port.
5. Connect the ESP32 to the computer.
6. Upload the program with motor power disconnected.
7. Power on the robot.
8. Connect to the LightSeekingRobot Wi-Fi network.
9. Open 192.168.4.1 in a web browser.
10. Verify sensor readings and press START to operate
    the robot.

## Repository Structure

    Zig-Zag-Zealots/
    ├── zig_zag_zealots.ino
    └── README.md

The Arduino file contains the complete firmware,
including motor control, sensor processing,
obstacle avoidance and the embedded HTML, CSS
and JavaScript dashboard.

## Limitations

- The ultrasonic sensor detects frontal obstacles only.
- The 5 cm threshold may require adjustment depending
  on motor speed and stopping distance.
- A missing ultrasonic echo does not prevent movement.
- Wi-Fi disconnection does not automatically stop the robot.
- LDR readings may be affected by electrical noise
  and power supply fluctuations.

## Future Enhancements

- Improved light intensity filtering
- Multiple directional light sensors
- Additional obstacle detection sensors
- Automatic motor speed adjustment
- Wi-Fi disconnection safety mechanism
- Battery level monitoring

## Applications

- Bio-inspired robotics
- Autonomous navigation
- Embedded systems
- Light source detection
- Internet of Things
- Educational robotics

