# GHOSTGUARD

<div align="center">

### SEE BEYOND THE VISIBLE.

**A Multicore Embedded Sensor-Fusion & Real-Time Telemetry Platform**

Powered by the **Infineon PSoC™ Edge E84 AI Kit**

<br>

![Platform](https://img.shields.io/badge/PLATFORM-PSoC%20Edge%20E84-006699?style=for-the-badge&logo=infineon&logoColor=white)
![Architecture](https://img.shields.io/badge/ARCHITECTURE-Cortex--M33%20%2B%20M55-202020?style=for-the-badge)
![Language](https://img.shields.io/badge/LANGUAGE-C%20%7C%20Python-00599C?style=for-the-badge&logo=c)
![IDE](https://img.shields.io/badge/IDE-ModusToolbox%203.9-4B275F?style=for-the-badge)

[Overview](#overview) · [Features](#implemented-features) · [Architecture](#system-architecture) · [Hardware](#hardware--wiring) · [Getting Started](#getting-started) · [Roadmap](#roadmap)

</div>

---

## 01 / Overview

**GhostGuard** is a multicore embedded sensing and diagnostics platform built around the **Infineon PSoC™ Edge E84 AI Kit (`KIT_PSE84_AI`)**.

It integrates inertial, magnetic, and environmental sensing into a unified embedded system, combining real-time sensor acquisition, graphical visualization, and host-side telemetry.

The firmware leverages Infineon's TrustZone-enabled multicore architecture, with sensor acquisition and display rendering running on the Cortex-M33 Non-Secure application.

An external **1.14-inch ST7789V SPI display** provides an interactive three-screen telemetry HUD, while ANSI-formatted USB-UART output enables live monitoring through a companion Python application.

<details>
<summary><strong>Current development status</strong></summary>

- [x] Multicore boot foundation
- [x] Onboard sensor integration
- [x] Sensor calibration and heading calculation
- [x] Custom ST7789V display driver
- [x] Three-screen interactive HUD
- [x] USB-UART telemetry
- [x] Python host visualizer
- [ ] Tilt-compensated compass fusion
- [ ] 60 GHz FMCW radar integration
- [ ] Cortex-M55 signal-processing pipeline

</details>

---

## 02 / Implemented Features

### Sensor Acquisition

| Sensor | Interface | Measurements |
|:---|:---:|:---|
| **BMM350** Magnetometer | I3C | 3-axis magnetic field, heading |
| **BMI270** IMU | I2C | 3-axis acceleration, angular velocity |
| **SHT40** Environmental | I2C | Temperature, relative humidity |

**Magnetic sensing**
- Real-time magnetic field measurements in µT.
- Hard-iron calibration offsets.
- Live heading calculation from 0° to 360°.

**Motion sensing**
- Accelerometer measurements scaled to ±2g.
- Gyroscope measurements scaled to ±2000 °/s.
- Roll and pitch tracking.

**Environmental monitoring**
- Ambient temperature monitoring.
- Relative humidity measurement.

### Custom Display Driver

**ST7789V · 135 × 240 · SPI**

A lightweight, zero-dependency C display driver designed specifically for the external TFT panel.

Implemented graphics primitives:

- RGB565 color definitions.
- Rectangle filling.
- Bresenham line drawing.
- Circle drawing.
- Built-in 5 × 7 ASCII bitmap font.
- Partial screen updates to reduce unnecessary redraws.

### Interactive Telemetry HUD

The onboard USER BTN1 switches between three real-time visualization screens.

| Screen | Interface | Description |
|:---:|:---|:---|
| `01` | Sensor Overview | Live MAG, ACC, GYR and ENV readings |
| `02` | Digital Compass | 360° dial, cardinal markers and magnetic needle |
| `03` | Bubble Level | Accelerometer-driven 2D tilt visualization |

### Host-Side Telemetry

The embedded firmware streams ANSI-colored sensor telemetry over KitProg3 USB-UART.

- Serial communication at 115200 baud.
- Color-coded terminal output.
- Python-based host visualizer (`gui.py`).
- Live sensor monitoring.

---

## 03 / System Architecture

GhostGuard uses the PSoC Edge E84 multicore architecture, separating secure boot responsibilities, non-secure application execution, and planned signal-processing workloads.

```text
                 GHOSTGUARD PLATFORM
                         |
                  EXTENDED BOOT (XIP)
                         |
             +-----------+-----------+
             |                       |
       CORTEX-M33 SECURE       CORTEX-M33 NON-SECURE
          proj_cm33_s             proj_cm33_ns
             |                       |
       TrustZone Setup          Sensor Acquisition
       Memory Protection             |
       Port 16 Unlock          +----+-----+
                               |    |     |
                             BMM350 BMI270 SHT40
                               |    |     |
                               +----+-----+
                                    |
                              Sensor Processing
                                    |
                         +----------+----------+
                         |                     |
                    ST7789V HUD           UART Telemetry
                         |                     |
                    SPI Display           Python GUI
                                   
                         CORTEX-M55
                        proj_cm55
                            |
                     FUTURE PIPELINE
                            |
                    BGT60TR13C RADAR
                    DSP / EDGE AI
```

### Processing Responsibilities

| Core / Project | Responsibility |
|:---|:---|
| Cortex-M33 Secure | TrustZone security, memory protection and peripheral access configuration |
| Cortex-M33 Non-Secure | Sensor acquisition, display rendering and UART telemetry |
| Cortex-M55 | Planned radar signal processing and Edge AI inference |

---

## 04 / Hardware & Wiring

### Main Components

| Component | Hardware |
|:---|:---|
| Main Controller | Infineon PSoC Edge E84 AI Kit |
| Magnetometer | BMM350 |
| IMU | BMI270 |
| Environmental Sensor | SHT40 |
| Display | ST7789V 1.14-inch SPI TFT |
| Radar (Planned) | Infineon BGT60TR13C |
| Development Environment | ModusToolbox 3.9 |

### ST7789V Display Connections

**Connection point:** KIT_PSE84_AI · Top-left 3.3 V Header J14

| Display Pin | PSoC Edge Pin | Function |
|:---|:---|:---|
| GND | GND | Ground |
| VCC | VDD_3V3 | 3.3 V Power |
| SCL | P16_0 | SPI Clock |
| SDA | P16_1 | SPI MOSI |
| CS | P16_3 | Chip Select |
| DC | P16_4 | Data / Command |
| RES | P16_5 | Hardware Reset |
| BLK | P16_6 | Backlight Control |

> **Hardware note:** Port 16 operates in the 3.3 V logic domain and shares traces with the DVP camera connector. Keep the camera module disconnected while the ST7789V display is connected.

---

## 05 / Getting Started

### Requirements

- Infineon PSoC Edge E84 AI Kit (`KIT_PSE84_AI`).
- ModusToolbox 3.9.
- ST7789V 1.14-inch SPI TFT.
- Python environment for the host visualizer.

### Clone the Repository

```bash
git clone https://github.com/Gavinduachintha/Ghost-guard
cd Ghost-guard
```

### Build & Program

Open the project in ModusToolbox 3.9 and select `KIT_PSE84_AI`.

**Step 1 — Secure application**

Build and program:

```text
proj_cm33_s
```

This configures the TrustZone security environment and the required Non-Secure peripheral permissions.

**Step 2 — Non-Secure application**

Build and program:

```text
proj_cm33_ns
```

Press the RESET button on the development board after programming.

**Step 3 — Launch the HUD**

Press USER BTN1 to navigate through:

1. Sensor Overview
2. Digital Compass
3. Bubble Level

**Step 4 — Monitor telemetry**

Connect to the KitProg3 USB-UART interface.

```text
Baud rate : 115200
Data bits : 8
Parity    : None
Stop bits : 1
```

Alternatively, launch the Python companion:

```bash
python gui.py
```

---

## 06 / Development Roadmap

GhostGuard is being developed incrementally, expanding from sensor acquisition into radar-based sensing and multicore edge processing.

| Status | Milestone |
|:---:|:---|
| [x] | Multicore boot foundation (CM33 Secure + Non-Secure) |
| [x] | BMM350 I3C magnetometer integration |
| [x] | Hard-iron magnetic calibration |
| [x] | BMI270 IMU integration |
| [x] | SHT40 environmental sensing |
| [x] | Custom ST7789V SPI display driver |
| [x] | Three-screen interactive telemetry HUD |
| [x] | ANSI-colored UART telemetry |
| [x] | Python host visualizer |
| [ ] | Tilt-compensated compass fusion |
| [ ] | BGT60TR13C FMCW radar acquisition |
| [ ] | Range and motion detection |
| [ ] | Cortex-M33 ↔ Cortex-M55 IPC pipeline |
| [ ] | Edge AI inference |

---

<div align="center">

### GHOSTGUARD

**SEE BEYOND THE VISIBLE.**

*Built with C, Python, sensors, and silicon.*

[GitHub Repository](https://https://github.com/Gavinduachintha/Ghost-guard)

</div>
