<div align="center">

# GHOSTGUARD
### Intelligent Radar-Based Sensing & Detection

**A multicore embedded sensing platform powered by Infineon PSoC Edge E84.**

<br/>

[![Platform](https://img.shields.io/badge/Platform-PSoC%20Edge%20E84-202020?style=for-the-badge&logo=infineon&logoColor=white)](https://www.infineon.com/)
[![MCU](https://img.shields.io/badge/Architecture-Cortex--M33%20%2B%20M55-202020?style=for-the-badge)](https://www.infineon.com/)
[![Language](https://img.shields.io/badge/Language-C-202020?style=for-the-badge&logo=c&logoColor=white)](https://en.wikipedia.org/wiki/C_(programming_language))
[![IDE](https://img.shields.io/badge/IDE-ModusToolbox%203.9-202020?style=for-the-badge)](https://www.infineon.com/modustoolbox)

<br/>

*See beyond the visible.*

</div>

---

## Overview

**GhostGuard** is an embedded radar-based sensing and detection platform built around the **Infineon PSoC Edge E84**. It combines millimeter-wave radar, inertial sensing, magnetic-field measurement, and environmental sensing in a multicore architecture designed for real-time signal processing and intelligent detection.

The firmware builds upon Infineon's PSoC Edge Hello World reference project, evolving its multicore boot foundation into a dedicated sensing application.

> [!NOTE]
> GhostGuard is under active development. Sensor acquisition and processing capabilities are being integrated incrementally. Features described as planned are not yet represented as completed functionality.

## Live demonstrations

See GhostGuard running on the PSoC Edge E84 development platform.

### Demo 01 — Hardware operation

[![Watch Demo 01](https://img.shields.io/badge/▶_Watch_Demonstration_01-242424?style=for-the-badge&logo=github&logoColor=white)](https://github.com/Gavinduachintha/Ghost-guard/blob/main/assets/Recording%202026-12-16%20184459.mp4)

[Open recording: 18:44](https://github.com/Gavinduachintha/Ghost-guard/blob/main/assets/Recording%202026-12-16%20184459.mp4)

### Demo 02 — Sensor demonstration

[![Watch Demo 02](https://img.shields.io/badge/▶_Watch_Demonstration_02-242424?style=for-the-badge&logo=github&logoColor=white)](https://github.com/Gavinduachintha/Ghost-guard/blob/main/assets/Recording%202026-12-16%20185204.mp4)

[Open recording: 18:52](https://github.com/Gavinduachintha/Ghost-guard/blob/main/assets/Recording%202026-12-16%20185204.mp4)

> **Tip:** Open the recordings on GitHub to watch the full-resolution videos.

## System at a glance

| Component | Role |
|:--|:--|
| **PSoC Edge E84** | Main embedded processing platform |
| **BGT60TR13C** | 60 GHz-class FMCW radar sensing |
| **BMI270** | 6-axis accelerometer and gyroscope |
| **BMM350** | 3-axis magnetometer |
| **SHT40** | Temperature and relative humidity sensing |
| **CM33 + CM55** | Multicore application and processing architecture |

## Hardware platform

| Radar | Inertial | Environmental |
|:--:|:--:|:--:|
| **BGT60TR13C** | **BMI270** | **SHT40** |
| FMCW radar | Accelerometer + gyroscope | Temperature + humidity |
| Range and motion sensing | Motion and orientation data | Environmental context |

### Sensor suite

- **BGT60TR13C radar** — Provides radar measurements for range, motion, and target-analysis workflows.
- **BMI270 IMU** — Supplies acceleration and angular-velocity measurements.
- **BMM350 magnetometer** — Provides magnetic-field measurements for heading and orientation-related applications.
- **SHT40 environmental sensor** — Measures ambient temperature and relative humidity.

## Multicore architecture

GhostGuard retains the three-project boot architecture of the Infineon reference application.

```text
┌──────────────────────────┐
│      EXTENDED BOOT       │
│   External Flash / XIP   │
└────────────┬─────────────┘
             │
┌────────────▼─────────────┐
│       CM33 SECURE        │
│                          │
│  Security configuration  │
│  Memory protection       │
│  Application launch      │
└────────────┬─────────────┘
             │
┌────────────▼─────────────┐
│     CM33 NON-SECURE      │
│                          │
│  Sensor initialization   │
│  Radar acquisition       │
│  IMU / Magnetometer      │
│  Environmental sensing   │
│  System diagnostics      │
└────────────┬─────────────┘
             │
     Inter-core interface
             │
┌────────────▼─────────────┐
│          CM55            │
│                          │
│  Radar signal processing │
│  Motion analysis         │
│  Sensor fusion           │
│  Edge AI (planned)       │
└──────────────────────────┘
```

| Core / stage | Responsibility |
|:--|:--|
| Extended Boot | Starts the secure application from external flash |
| CM33 Secure | Configures security and launches the non-secure application |
| CM33 Non-Secure | Sensor acquisition, peripheral management, and system coordination |
| CM55 | Dedicated processing workloads as they are implemented |

The CM33 Non-Secure application is the primary development target for sensor integration. CM55 is intended to host computationally intensive workloads as the processing pipeline evolves.

## Firmware capabilities

### Current development focus

- [x] PSoC Edge E84 project foundation
- [x] Infineon multicore boot architecture retained
- [x] CM33 Non-Secure application as the primary sensor integration target
- [ ] Unified GhostGuard sensor initialization
- [ ] Integrated radar and sensor acquisition loop
- [ ] Structured diagnostic output over UART
- [ ] Robust sensor error handling
- [ ] CM33–CM55 inter-core data exchange
- [ ] Radar signal-processing pipeline
- [ ] Motion and target detection
- [ ] Sensor fusion
- [ ] Edge AI inference

*Checklist items indicate project integration status, not capabilities implied by the original Hello World example.*

## Software environment

| Requirement | Version / configuration |
|:--|:--|
| Development board | KIT_PSE84_AI |
| MCU | Infineon PSoC Edge E84 |
| IDE / SDK | ModusToolbox 3.9 |
| Language | C |
| Toolchain | GNU Arm Embedded Compiler (`GCC_ARM`) |
| Application target | CM33 Non-Secure |
| Boot model | External flash, Execute In Place (XIP) |

## Getting started

### 1. Install the development environment

Install [ModusToolbox](https://www.infineon.com/modustoolbox) and the required PSoC Edge device support packages.

### 2. Clone the repository

```bash
git clone https://github.com/Gavinduachintha/Ghost-guard.git
cd Ghost-guard
```

### 3. Open the project

Import the project into ModusToolbox 3.9 and select the `KIT_PSE84_AI` target.

Open the CM33 Non-Secure project for sensor application development.

### 4. Build and program

Build the required projects using the existing multicore build configuration. Preserve the secure boot and CM55 project dependencies when programming the complete application.

### 5. Monitor UART output

Connect the board through its KitProg3 USB interface and open the corresponding serial port.

Configure the terminal:

| Parameter | Value |
|:--|:--|
| Baud rate | 115200 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Flow control | None |

The firmware's diagnostic output is used to monitor startup and sensor initialization.

## Development principles

- **Modular firmware:** Keep sensor drivers and application logic separated.
- **Incremental integration:** Validate each sensor before combining acquisition paths.
- **Multicore where it matters:** Keep acquisition reliable and move compute-intensive processing to CM55 when appropriate.
- **Hardware-aware implementation:** Use the supported Infineon libraries and board configuration.
- **Observable systems:** Make initialization, sensor status, and runtime errors visible through diagnostics.

## Project direction

GhostGuard is being developed in stages:

1. Establish a reliable multicore firmware foundation.
2. Integrate and validate the complete sensor suite.
3. Define inter-core communication and data ownership.
4. Develop radar processing and motion-analysis pipelines.
5. Introduce sensor fusion and intelligent detection.

## Acknowledgements

Built on the Infineon PSoC Edge MCU ecosystem and the official [PSoC Edge Hello World example](https://github.com/Infineon/mtb-example-psoc-edge-hello-world).

- [Infineon ModusToolbox](https://www.infineon.com/modustoolbox)
- [PSoC Edge E84 AI Kit](https://www.infineon.com/KIT_PSE84_AI)
- [Infineon Developer Center](https://www.infineon.com/)

---

<div align="center">

**GHOSTGUARD**

*Embedded sensing. Radar intelligence. Multicore processing.*

<sub>Developed with curiosity and C.</sub>

</div>
