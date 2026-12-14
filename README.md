# ESP32-S3 Custom Gamepad Prototype

A custom multi-input gaming controller prototype powered by the **ESP32-S3** microcontroller. Designed and validated in Wokwi before transitioning to physical PCB/enclosure assembly, the project implements bare-metal I2C communication for motion sensing, analog trigger mapping, and PWM rumble feedback.

## Features
* **10 Digital Inputs:** Full D-Pad (Up, Down, Left, Right), face buttons (Y, X, A, B), and shoulder bumpers (LB, RB) with internal pull-up debouncing.
* **Dual Analog Triggers:** 12-bit ADC resolution (`0–4095`) on `LT` and `RT` mapped to PWM feedback.
* **6-Axis Motion Tracking (IMU):** Direct I2C register-level communication with an **MPU6050** accelerometer/gyroscope (`0x68`) for Roll & Pitch tilt calculation.
* **Rumble Feedback Simulation:** PWM-driven output simulating haptic motor intensity based on trigger pressure and button events.

## Hardware Pinout (ESP32-S3-DevKitC-1)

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

## Wiring Diagram
![Wiring Diagram](images/circuit.png)

## Roadmap
- [x] Hardware schematic & pin allocation validation
- [x] Register-level I2C communication with MPU6050
- [x] Trigonometry-based Roll & Pitch angle calculation (`atan2`)
- [ ] BLE / USB HID Gamepad profile integration for PC/Steam compatibility
- [ ] Physical assembly with Hall Effect joysticks & 3D-printed enclosure