<div align="center">

# ESP32-S3 Modular Gamepad & Wearable Motion Controller Ecosystem

An open-source, modular gaming controller and wireless wearable motion-input ecosystem powered by **ESP32-S3** and **ESP32-C3** microcontrollers.

[![Phase](https://img.shields.io/badge/Phase-1%20(Wokwi%20Simulation)-0969DA?style=flat-square)](#development-roadmap)
[![MCU](https://img.shields.io/badge/MCU-ESP32--S3%20%7C%20ESP32--C3-24292F?style=flat-square)](#system-architecture-star-topology)
[![Framework](https://img.shields.io/badge/Framework-Arduino-00979D?style=flat-square)](#getting-started)
[![Protocol](https://img.shields.io/badge/Protocol-I2C%20%7C%20ESP--NOW%20%7C%20BLE%20%7C%20HID-6E40C9?style=flat-square)](#system-architecture-star-topology)
[![License](https://img.shields.io/badge/License-TBD-lightgrey?style=flat-square)](#license)

</div>

---

## Overview

Designed for traditional gaming and motion-controlled interactive experiences, this system combines a primary ergonomic gamepad with wireless wrist and ankle bands to capture full-body movement and translate physical gestures directly into in-game inputs.

> [!NOTE]
> **Project Status:** Phase 1 is currently being developed in the **Wokwi simulator**. The input and output layer of the gamepad is complete in simulation. Native USB/BLE HID output and physical hardware assembly are the next steps. Wearable satellite nodes and the companion configuration interface are planned and not yet started.

---

## Table of Contents

- [System Architecture (Star Topology)](#system-architecture-star-topology)
- [Features](#features)
- [Controls Mapping](#controls-mapping)
- [Hardware Pinout](#hardware-pinout-primary-hub-esp32-s3-devkitc-1)
- [Wiring Diagram](#wiring-diagram-phase-1-prototype)
- [Design Notes & Known Limitations](#design-notes--known-limitations)
- [Getting Started](#getting-started)
- [Repository Structure](#repository-structure)
- [Development Roadmap](#development-roadmap)
- [License](#license)

---

## System Architecture (Star Topology)

The ecosystem is designed around a low-latency **ESP-NOW Star Topology** centered on the primary controller.

```mermaid
flowchart TB
    PC["PC / Host\n(USB / BLE HID Gamepad)"]
    APP["Companion Config App\n(BLE - Planned)"]

    subgraph HUB["Primary Hub (Right-Hand Gamepad)"]
        S3["ESP32-S3-DevKitC-1\n21 Buttons | 2 Sticks | 2 Triggers\nMPU6050 IMU | 2x Rumble PWM"]
    end

    subgraph NODES["Wearable Motion Nodes (Planned)"]
        LW["Left Wrist Band\nESP32-C3 SuperMini\n6-Axis IMU"]
        LA["Left Ankle Band\nESP32-C3 SuperMini\n6-Axis IMU"]
        RA["Right Ankle Band\nESP32-C3 SuperMini\n6-Axis IMU"]
    end

    LW -- "ESP-NOW" --> S3
    LA -- "ESP-NOW" --> S3
    RA -- "ESP-NOW" --> S3
    S3 -- "USB / BLE HID" --> PC
    S3 -. "BLE (Planned)" .-> APP
```

* **Primary Hub (Right-Hand Gamepad, ESP32-S3):** Reads 21 digital buttons, 2 analog thumbsticks, and 2 analog triggers; drives two haptic rumble channels; and reads a local MPU6050 IMU. *Planned:* Aggregate wireless packets from wearable satellite nodes and expose a native USB/BLE HID Gamepad interface to the PC.
* **Wearable Satellite Nodes (2x Ankle + 1x Left Wrist, ESP32-C3 SuperMini):** *Planned.* Lightweight Velcro-strap modules equipped with 6-axis IMU motion sensors to trigger in-game actions, movement axes, and custom gesture macros over ESP-NOW.
* **Companion Configuration Interface (BLE):** *Planned.* Allows profile switching, gesture-to-button mapping, and sensitivity tuning.

---

## Features

| Feature | Status |
| :--- | :--- |
| 21 digital buttons (face, D-Pad, bumpers, stick clicks, Menu/View/Share/Guide, 4 back paddles, profile) | Implemented (Wokwi) |
| I/O expansion with two daisy-chained `74HC165` shift registers (16 inputs over 3 GPIOs) | Implemented (Wokwi) |
| 2 analog thumbsticks with deadzone and 16-bit output scaling (`-32767` to `+32767`) | Implemented (Wokwi) |
| 2 analog triggers (12-bit ADC, `0–4095`) | Implemented (Wokwi) |
| `MPU6050` tilt tracking (Roll & Pitch via `atan2`, register-level I2C at `0x68`) | Implemented (Wokwi) |
| Heavy + light haptic rumble channels (PWM; LEDs stand in for motors in simulation) | Implemented (Wokwi) |
| Controller light with toggle button (software edge detection + 50 ms debounce) | Implemented (Wokwi) |
| Profile button cycling through 3 profiles | Implemented (switching only) |
| Paddle remapping per profile | Planned |
| Native USB / BLE HID Gamepad & XInput compatibility | Planned |
| Rumble driven by host (game) output reports | Planned |
| Stick center auto-calibration on real hardware | Planned |
| 6-axis IMU sensor fusion (gyroscope + accelerometer complementary filter) | Planned |
| ESP-NOW wearable motion network and gesture-to-input mapping | Planned |

---

## Controls Mapping

| Control | Connection | Role |
| :--- | :--- | :--- |
| **A, B, X, Y** | Shift register #1 | Face buttons |
| **D-Pad (Up, Down, Left, Right)** | Shift register #1 | Directional pad |
| **LB, RB** | ESP32-S3 GPIO | Shoulder buttons |
| **LT, RT** | ESP32-S3 ADC | Analog triggers |
| **L3, R3** | ESP32-S3 GPIO | Thumbstick clicks |
| **Menu, View, Share** | ESP32-S3 GPIO | System buttons |
| **Guide** | Shift register #2 | Xbox / Guide button |
| **Paddle 1–4** | Shift register #2 | Back paddles (remappable, planned) |
| **Profile** | Shift register #2 | Cycles the active profile |
| **LED Switch** | ESP32-S3 GPIO | Turns the controller light on/off (hardware feature, not a gamepad input) |

---

## Hardware Pinout (Primary Hub, ESP32-S3-DevKitC-1)

### Direct ESP32-S3 Pins

| Component | Function | ESP32-S3 Pin | Mode |
| :--- | :--- | :--- | :--- |
| `MPU6050` SDA / SCL | I2C (`0x68`) | `GPIO 8` / `GPIO 9` | I2C |
| Left Trigger (LT) | Analog | `GPIO 1` | ADC1 |
| Right Trigger (RT) | Analog | `GPIO 2` | ADC1 |
| Left stick VERT / HORZ | Analog | `GPIO 13` / `GPIO 12` | ADC2 |
| Left stick click (L3) | Digital | `GPIO 11` | `INPUT_PULLUP` |
| Right stick VERT / HORZ | Analog | `GPIO 4` / `GPIO 5` | ADC1 |
| Right stick click (R3) | Digital | `GPIO 40` | `INPUT_PULLUP` |
| LB / RB | Shoulder buttons | `GPIO 41` / `GPIO 7` | `INPUT_PULLUP` |
| Menu / View / Share | System buttons | `GPIO 3` / `GPIO 42` / `GPIO 18` | `INPUT_PULLUP` |
| LED Switch | Controller light toggle | `GPIO 10` | `INPUT_PULLUP` |
| Heavy rumble *(LED stand-in)* | Large motor channel | `GPIO 6` | PWM Output |
| Light rumble *(LED stand-in)* | Small motor channel | `GPIO 14` | PWM Output |
| Controller light | Status / ambient light | `GPIO 39` | Output |
| `74HC165` **PL** (load) | Shift register control | `GPIO 15` | Output |
| `74HC165` **CP** (clock) | Shift register control | `GPIO 16` | Output |
| `74HC165` **Q7** (data) | Shift register data | `GPIO 17` | Input |

> Direct buttons are **active-low** (internal pull-up enabled, pressed = `LOW`).

### Shift Register Chain (`2x 74HC165`)

Both chips share the `PL` and `CP` lines. Chip #1's `Q7` connects to the ESP32 (`GPIO 17`), chip #2's `Q7` connects to chip #1's `DS` input, and chip #2's `DS` is tied to `GND`. `CE` is tied to `GND` on both. Each read returns **16 bits**: chip #1 occupies bits `15–8` (read first), and chip #2 occupies bits `7–0`.

<details>
<summary><strong>Click to expand full 16-bit shift register table</strong></summary>

<br>

| Bit | Chip | Input Pin | Button |
| :---: | :---: | :---: | :--- |
| `15` | #1 | `D7` | D-Pad Left |
| `14` | #1 | `D6` | D-Pad Up |
| `13` | #1 | `D5` | A |
| `12` | #1 | `D4` | X |
| `11` | #1 | `D3` | D-Pad Down |
| `10` | #1 | `D2` | D-Pad Right |
| `9` | #1 | `D1` | B |
| `8` | #1 | `D0` | Y |
| `7`, `6` | #2 | `D7`, `D6` | Unused *(tied to GND)* |
| `5` | #2 | `D5` | Guide |
| `4` | #2 | `D4` | Profile |
| `3` | #2 | `D3` | Paddle 4 |
| `2` | #2 | `D2` | Paddle 3 |
| `1` | #2 | `D1` | Paddle 2 |
| `0` | #2 | `D0` | Paddle 1 |

</details>

> Expander buttons are **active-high**: one leg connects to `3V3`, the other leg to the `Dn` input, with a `10 kΩ` pull-down resistor from `Dn` to `GND` (pressed = `1`). The `74HC165` has no internal pull-ups, so unused inputs must be tied to `GND`.

---

## Wiring Diagram (Phase 1 Prototype)

![Wiring Diagram](images/circuit.png)

> [!TIP]
> The Wokwi `diagram.json` is the source of truth for the wiring. The pinout tables above serve as the recommended reference when building the physical prototype.

---

## Design Notes & Known Limitations

> [!IMPORTANT]
> **ADC2 & Wi-Fi / ESP-NOW Conflict:** On the ESP32-S3, `ADC2` (`GPIO 11–20`) cannot be used while the Wi-Fi driver is running. The planned ESP-NOW network will conflict with the left stick axes currently on `GPIO 12` / `GPIO 13`.
> **Planned Fix:** Move the left stick axes to `ADC1` pins (e.g., `GPIO 7` and `GPIO 10`) and relocate `RB` and the `LED switch` to the free inputs on shift register #2 (`D7`, `D6`).

* **Why 6-axis IMU instead of 9-axis:** Magnetometers inside 9-axis sensors are easily disrupted indoors by PC cases, monitors, speakers, and the controller's own rumble motor magnets. A 6-axis IMU (accelerometer + gyroscope) with sensor fusion delivers more reliable and stable tracking for gaming.
* **Reserved / special pins:** `GPIO 19` / `GPIO 20` are the native USB `D-` / `D+` lines and are kept free. `GPIO 3` is a strapping pin. `GPIO 39–42` are the default JTAG pins.
* **Stick calibration:** The stick conversion currently assumes a center value of `2048` and a deadzone of `150`. Real joystick modules require a startup calibration step.
* **Rumble drivers:** LEDs stand in for motors in simulation. On real hardware, each motor **must** be driven through a transistor/MOSFET with a flyback diode—never directly from a GPIO pin.
* **Simulation limits:** Wokwi cannot present a USB or BLE HID gamepad to a PC. HID development requires a physical ESP32-S3 board.
* **Serial debug:** Input state is printed at `115200` baud for testing; this output should be removed or disabled before HID output is added.

---

## Getting Started

1. Open the Wokwi project (see `wokwi-project.txt`), or import `diagram.json` and `sketch.ino` into a new Wokwi ESP32-S3 project.
2. Start the simulation and open the **Serial Monitor** (`115200` baud).
3. Press buttons, turn the trigger potentiometers, and move the joysticks to inspect live output values.

For a local build, use **Arduino IDE** or **PlatformIO** targeting the **`ESP32S3 Dev Module`** board.

---

## Repository Structure

```text
.
├── sketch.ino          # Firmware (Arduino framework)
├── diagram.json        # Wokwi circuit definition
├── wokwi-project.txt   # Link to the Wokwi project
├── images/
│   └── circuit.png     # Wiring diagram screenshot
└── README.md           # Project documentation
```

---

## Development Roadmap

### Phase 1: Core Gamepad Prototype *(Current)*
- [x] Hardware schematic & safe GPIO pin allocation in Wokwi
- [x] Register-level I2C communication with `MPU6050` (`0x68`)
- [x] Trigonometry-based Roll & Pitch tilt angle calculation (`atan2`)
- [x] I/O expansion with daisy-chained `74HC165` shift registers
- [x] Analog thumbsticks with deadzone and 16-bit scaling
- [x] Heavy/light rumble channels and controller light toggle
- [x] Guide, 4 paddles, and profile button (read and profile cycling)
- [ ] Refactor inputs into a single state structure ready for HID reports
- [ ] Paddle remapping and per-profile settings
- [ ] Native USB / BLE HID Gamepad & XInput compatibility for PC
- [ ] Physical breadboard/perfboard assembly & 3D-printed enclosure

### Phase 2: Wearable Motion Network
- [ ] Move analog inputs to `ADC1` to coexist with ESP-NOW *(see Design Notes)*
- [ ] Implement 6-axis IMU sensor fusion (gyroscope + accelerometer complementary filter) for smoother tilt and motion tracking
- [ ] Build 3 Velcro-strap satellite nodes (`ESP32-C3 SuperMini` + 6-axis IMU + LiPo) for ankles and left wrist
- [ ] Implement low-latency ESP-NOW wireless star network between straps and main hub
- [ ] Develop gesture-to-input mapping (e.g., leg/arm motion triggering game actions)

### Phase 3: Companion Configuration Interface
- [ ] Cross-platform configuration tool (BLE) for profile management and button/gesture mapping
- [ ] Sensitivity and deadzone tuning interface

---

## License

This project is licensed under the MIT License.