# ESP32-S3 Modular Gamepad & Wearable Exergaming Ecosystem

An open-source, modular gaming controller and wearable fitness/rehabilitation ecosystem powered by **ESP32-S3** and **ESP32-C3** microcontrollers. Designed with both traditional gaming and **TÜBİTAK 2209-A** healthcare/exergaming objectives in mind, the system combines a primary ergonomic gamepad with wireless wrist/ankle bands to track full-body motion, step/rep counts, joint range of motion, and real-time heart rate.

## System Architecture (Star Topology)

The ecosystem operates on a low-latency **ESP-NOW Star Topology** centered around the primary controller:
* **Primary Hub (Right-Hand Gamepad — ESP32-S3):** Reads 10 tactile buttons, dual analog triggers, PWM haptic rumble, and local 6-axis/9-axis IMU data while aggregating wireless packets from wearable satellite nodes and exposing a native **USB/BLE HID Gamepad** interface to PC.
* **Wearable Satellite Nodes (2x Ankle + 1x Left Wrist — ESP32-C3 SuperMini):** Lightweight, Velcro-strap modules equipped with IMU motion sensors and a **MAX30102 PPG sensor** (on the wrist node) for real-time heart rate (BPM) and SpO2 monitoring.
* **Companion Mobile App (BLE):** Connects via Bluetooth Low Energy to visualize step counts, workout repetitions, joint angle metrics for physical therapy, and heart-rate safety zones.

## Core & Planned Features
* **10 Digital Inputs & Dual Analog Triggers:** Full D-Pad, face buttons (`A, B, X, Y`), and bumpers (`LB, RB`) with internal pull-up debouncing, plus 12-bit ADC triggers (`LT, RT`).
* **6-Axis / 9-Axis Motion Tracking:** Direct register-level I2C communication with **MPU6050** (`0x68`) for Roll & Pitch calculation, engineered for seamless upgrade to 9-axis **ICM-20948 / BNO055** (zero-drift Yaw tracking).
* **Biometric Monitoring (MAX30102):** Wrist-mounted optical heart-rate and blood oxygen tracking via I2C to monitor exercise intensity and trigger fatigue/overexertion alerts during rehabilitation.
* **Adaptive Accessibility Calibration:** Software-configurable force/travel curves allowing users with limited muscle strength to map partial trigger pulls or restricted wrist angles to full in-game inputs.
* **PWM Haptic Feedback:** Dynamic rumble feedback driven by trigger pressure, button events, and in-game telemetry.

## Hardware Pinout (Primary Hub — ESP32-S3-DevKitC-1)

| Component | Function | ESP32-S3 Pin | Protocol / Mode |
| :--- | :--- | :--- | :--- |
| **MPU6050 (SDA)** | I2C Data | `GPIO 8` | I2C (`0x68`) |
| **MPU6050 (SCL)** | I2C Clock | `GPIO 9` | I2C (`0x68`) |
| **Left Trigger (LT)** | Analog Input | `GPIO 1` | ADC (`0–4095`) |
| **Right Trigger (RT)** | Analog Input | `GPIO 2` | ADC (`0–4095`) |
| **Rumble / Status LED** | Haptic Feedback | `GPIO 6` | PWM `OUTPUT` |
| **Button A / B / X / Y** | Face Buttons | `GPIO 7, 38, 5, 4` | `INPUT_PULLUP` |
| **LB / RB** | Shoulder Buttons | `GPIO 3, 10` | `INPUT_PULLUP` |
| **D-Pad (U / D / L / R)** | Directional Pad | `GPIO 12, 14, 13, 11` | `INPUT_PULLUP` |

## Wiring Diagram (Phase 1 Prototype)
![Wiring Diagram](images/circuit.png)

## Development Roadmap

### Phase 1: Core Gamepad Prototype (Current)
- [x] Hardware schematic & safe GPIO pin allocation in Wokwi
- [x] Register-level I2C communication with MPU6050 (`0x68`)
- [x] Trigonometry-based Roll & Pitch tilt angle calculation (`atan2`)
- [ ] Native USB / BLE HID Gamepad & XInput compatibility for PC
- [ ] Physical breadboard/perfboard assembly & 3D-printed PLA+ enclosure

### Phase 2: Wearable Sensor Network & Biometrics (TÜBİTAK 2209-A)
- [ ] Upgrade primary IMU to 9-axis sensor (`ICM-20948` / `BNO055`) for drift-free 3D orientation
- [ ] Build 3 Velcro-strap satellite nodes (`ESP32-C3 SuperMini` + IMU + LiPo) for ankles and left wrist
- [ ] Integrate **MAX30102** PPG heart-rate & SpO2 sensor on the left-wrist strap via I2C
- [ ] Implement low-latency **ESP-NOW** wireless star network between straps and main hub
- [ ] Develop adaptive sensitivity calibration for motor-impaired users

### Phase 3: Companion Mobile Application & Exergaming Suite
- [ ] Cross-platform mobile app (BLE) for step counting, rep tracking, and live BPM/SpO2 telemetry
- [ ] Physical therapy & rehabilitation mode (joint range-of-motion logging & heart-rate safety thresholds)
- [ ] Custom exergaming demo (motion-controlled tennis/fitness mini-game)
