# care_massage_cat 🐱💆

An intelligent cat mood detector, interactive pet toy, and gentle soothing massager built around the **Seeed Studio XIAO ESP32-C3** and **MPU-6050** 6-axis motion sensor.

---

## Overview

Cats express their emotional state through distinct movement dynamics—from the rhythmic low-frequency micro-vibrations of purring and kneading, to sudden high-acceleration bursts during play, to flat immobility while resting.

`care_massage_cat` monitors motion dynamics in real time using an MPU-6050 accelerometer/gyroscope, estimates pet activity states via a low-pass vector magnitude filter, and drives dual miniature coin vibration motors with soothing haptic rhythms.

---

## Hardware Architecture

### Core Components
- **Microcontroller:** Seeed Studio XIAO ESP32-C3 (RISC-V 160MHz, built-in USB-C, BLE/Wi-Fi)
- **Inertial Measurement Unit:** GY-521 (MPU-6050 6-DOF Accelerometer & Gyroscope via I2C)
- **Actuators:** Dual 1027 3V Coin Vibration Motors
- **Motor Driver Circuit:** Dual 2N2222 NPN BJT transistors with 1N4148 flyback diodes to protect against inductive spikes
- **Power:** 3.7V LiPo battery via JST-PH or USB-C 5V regulation

### Schematic Pinout
| Signal | XIAO ESP32-C3 Pin | Target Component | Description |
| :--- | :--- | :--- | :--- |
| **I2C SDA** | `GPIO6` (D4) | MPU-6050 SDA | Serial Data line |
| **I2C SCL** | `GPIO7` (D5) | MPU-6050 SCL | Serial Clock line |
| **Motor L** | `GPIO2` (D0) | 2N2222 Base (via 1kΩ) | Left coin massager PWM |
| **Motor R** | `GPIO3` (D1) | 2N2222 Base (via 1kΩ) | Right coin massager PWM |
| **Mode Key**| `GPIO4` (D2) | Tactile Button (GND) | Manual mode override |
| **Status**  | `GPIO8` (Built-in) | Onboard LED | System status indicator |

---

## System State Machine

The firmware processes normalized acceleration vector magnitude:
$$\|A\| = \sqrt{a_x^2 + a_y^2 + a_z^2}$$

A single-pole digital low-pass filter ($\alpha = 0.2$) smooths mechanical noise:
$$A_{\text{filt}} = \alpha \cdot \|A\| + (1 - \alpha) \cdot A_{\text{filt}}$$

Based on deviation $\Delta = |A_{\text{filt}} - 1.0\text{g}|$, the state transitions between:

1. **`CAT_RESTING` ($\Delta \le 0.12\text{g}$):**
   - Cat is sleeping or lying down quietly.
   - Motors stay completely OFF to avoid disturbing the pet.
2. **`CAT_PURRING` ($0.12\text{g} < \Delta \le 0.45\text{g}$):**
   - Gentle, rhythmic low-intensity haptic pulses (150ms on / 450ms off) to reinforce calm behavior.
3. **`CAT_PLAYFUL` ($\Delta > 0.45\text{g}$):**
   - Cat is running, swatting, or jumping.
   - Alternating left/right rapid bursts to act as an engaging interactive toy.
4. **`CAT_MANUAL_MASSAGE` (Button Override):**
   - Steady therapeutic vibration for petting sessions.

---

## Repository Structure

```
care_massage_cat/
├── BOM.md                  # Bill of materials with part numbers & pricing
├── BOM.csv                 # Tabular CSV export for PCB manufacturing
├── Firmware/
│   └── care_massage_cat/
│       └── care_massage_cat.ino # Arduino C++ firmware
├── PCB/                    # KiCad schematic, board layout, and Gerber files
└── docs/                   # Assembly notes and wiring guides
```

---

## Getting Started

1. Open `Firmware/care_massage_cat/care_massage_cat.ino` in Arduino IDE or VS Code.
2. Select Board: **XIAO_ESP32C3** (under ESP32 Arduino Core).
3. Connect XIAO ESP32-C3 via USB-C, compile, and upload.
4. Open the Serial Monitor at **115200 baud** to observe real-time sensor calibration and state transitions.
