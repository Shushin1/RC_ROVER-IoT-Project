# RC Rover (ESP32 IoT Project)

Wi-Fi controlled 6-wheel rover built with an ESP32 and an ESP32-CAM. The ESP32 creates its own Wi-Fi network and hosts a web page for driving, moving the pickup arm, viewing the live camera feed, and running an automatic pickup mode.

<img src="docs/rover.jpeg" alt="RC Rover" width="550">

## Features

- **Web Control:** Hosted at `192.168.4.1` with motor controls, arm/claw/sweeper controls, horn, and live ultrasonic distance.
- **Live Video:** Separate ESP32-CAM connects to the rover (`192.168.4.50`) and streams on port `81`.
- **Auto-Pickup:** Uses an HC-SR04 sensor to detect objects between 4 cm and 15 cm and runs a lower -> grab -> lift -> release -> sweep sequence.

## Repository Structure

``` 
├── rover/
│   ├── rover.ino        # Main ESP32 code
│   └── dashboard.h      # Web interface (HTML/CSS/JS)
├── esp32_cam/
│   └── esp32_cam.ino    # ESP32-CAM code
└── docs/
    ├── rover.jpg        # Photo of the built rover
    └── schematic.svg    # KiCad schematic
```

## Hardware Components

- 1x ESP32
- 1x ESP32-CAM
- 3x L298N Motor Drivers
- 6x TT DC Motors
- 5x SG90 Servos (camera pan, sweeper, 2x loader arm, claw)
- 1x HC-SR04 Ultrasonic Sensor + 1 kΩ and 2 kΩ resistors (voltage divider for `ECHO`)
- 1x Buzzer
- 1x 3S LiPo Battery (11.1 V)
- 2x LM2596 Buck Converters (1x 5 V for ESP32s/sensor, 1x 6 V for servos)
- 1x 1000 µF Capacitor (on the 5 V rail)

## Pinout (ESP32)

| Component | Pin | GPIO |
| :--- | :--- | :--- |
| L298N Left (x3) | `IN1` | 32 |
| | `IN2` | 33 |
| | `ENA` | 27 |
| L298N Right (x3) | `IN3` | 25 |
| | `IN4` | 26 |
| | `ENB` | 14 |
| Servos | Camera Pan | 13 |
| | Sweeper | 12 |
| | Loader 1 | 5 |
| | Loader 2 | 4 |
| | Claw | 19 |
| HC-SR04 | `TRIG` | 18 |
| | `ECHO` | 23 |
| Buzzer | `+` | 17 |

All components share a common `GND`.

## Schematic

![Electrical Schematic](docs/schematic.svg)

## Setup & Usage

### Requirements
- Arduino IDE with the **esp32** board package
- **ESP32Servo** library

### Flashing
1. **Main ESP32:** Open `rover/rover.ino` (with `dashboard.h` in the same folder), select **ESP32 Dev Module**, and upload.
2. **ESP32-CAM:** Open `esp32_cam/esp32_cam.ino`, select **AI Thinker ESP32-CAM**, enable **PSRAM**. Use an ESP32-CAM programmer board to upload the code.

### Running
1. Power on the rover (Rocker switch on the back).
2. Connect to Wi-Fi:
  - **SSID:** `Rover-AP`
  - **Password:** `password123`
3. Open `http://192.168.4.1` in your browser.