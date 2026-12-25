# care_massage_cat

A small cat activity sensor and vibration massager built with a **Seeed Studio XIAO ESP32-C3** and an **MPU-6050** 6-axis IMU.

It reads acceleration magnitude from the MPU-6050, smooths out noise with a low-pass filter, guesses whether the cat is resting, purring, or playing, and drives two tiny coin vibration motors accordingly.

## Hardware
- **MCU**: Seeed Studio XIAO ESP32-C3 (USB-C, BLE/Wi-Fi)
- **IMU**: GY-521 (MPU-6050 over I2C)
- **Motors**: Two 1027 3V coin vibration motors
- **Driver**: Two 2N2222 NPN transistors with 1N4148 flyback diodes
- **Power**: 3.7V LiPo (JST-PH) or USB-C 5V

### Pinout
| Signal | XIAO ESP32-C3 Pin | Connected To | Notes |
| :--- | :--- | :--- | :--- |
| I2C SDA | `GPIO6` (D4) | MPU-6050 SDA | I2C data |
| I2C SCL | `GPIO7` (D5) | MPU-6050 SCL | I2C clock |
| Motor L | `GPIO2` (D0) | 2N2222 base (via 1k ohm) | Left motor PWM |
| Motor R | `GPIO3` (D1) | 2N2222 base (via 1k ohm) | Right motor PWM |
| Mode button | `GPIO4` (D2) | Tactile switch to GND | Manual override |
| Status LED | `GPIO8` | Onboard LED | Status indicator |

## State machine
The firmware computes acceleration magnitude:
$$\|A\| = \sqrt{a_x^2 + a_y^2 + a_z^2}$$

Then smooths it with a single-pole low-pass filter ($\alpha = 0.2$):
$$A_{\text{filt}} = \alpha \cdot \|A\| + (1 - \alpha) \cdot A_{\text{filt}}$$

Using $\Delta = |A_{\text{filt}} - 1.0\text{g}|$:
1. `CAT_RESTING` ($\Delta \le 0.12\text{g}$): Motors stay off.
2. `CAT_PURRING` ($0.12\text{g} < \Delta \le 0.45\text{g}$): Soft pulses (150ms on, 450ms off).
3. `CAT_PLAYFUL` ($\Delta > 0.45\text{g}$): Quick alternating left/right bursts.
4. `CAT_MANUAL_MASSAGE` (button press): Steady vibration.

## Repo layout
```
care_massage_cat/
├── BOM.md
├── BOM.csv
├── Firmware/care_massage_cat/care_massage_cat.ino
├── PCB/
└── docs/
```

## Flashing
1. Open `Firmware/care_massage_cat/care_massage_cat.ino` in Arduino IDE.
2. Pick **XIAO_ESP32C3** under ESP32 Arduino Core.
3. Plug in over USB-C, upload, and open Serial Monitor at 115200 baud.
