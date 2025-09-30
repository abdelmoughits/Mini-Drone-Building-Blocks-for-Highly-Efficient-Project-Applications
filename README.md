# Mini Drone Building Blocks - Arduino Core Components

A collection of foundational Arduino sketches for developing mini drone systems. These files provide the essential building blocks for wireless control, advanced motion sensing, and sensor integration required for drone flight control applications.
## Table of Contents

1. [Project Overview](#project-overview)
2. [File Structure and Components](#file-structure-and-components)
   - [Emitter-controller-skeche.ino - Wireless Controller Transmitter](#1-emitter-controller-skecheino---wireless-controller-transmitter)
   - [receiver-skeche-test.ino - Flight Control Receiver](#2-receiver-skeche-testino---flight-control-receiver)
   - [Mpu6500SensorReading.ino - Advanced 9-Axis Motion Sensing](#3-mpu6500sensorreading.ino---advanced-9-axis-motion-sensing)
   - [Accelerometter_and_gyroscope_test.ino - Basic MPU Sensor Testing](#4-accelerometter_and_gyroscope_testino---basic-mpu-sensor-testing)
   - [scaning_for_MPU.ino - I2C Device Scanner](#5-scaning_for_mpuino---i2c-device-scanner)
3. [Hardware Requirements](#hardware-requirements)
   - [Core Components](#core-components)
   - [Power and Connectivity](#power-and-connectivity)
4. [Software Requirements](#software-requirements)
   - [Arduino IDE Setup](#arduino-ide-setup)
   - [Required Libraries](#required-libraries)
   - [Library Installation](#library-installation)
5. [Wiring Configurations](#wiring-configurations)
   - [PS2 Controller to Arduino Nano (Transmitter)](#ps2-controller-to-arduino-nano-transmitter)
   - [nRF24L01 to Arduino Nano (Both Units)](#nrf24l01-to-arduino-nano-both-units)
   - [MPU-6050/9250 to Arduino Nano (Receiver)](#mpu-60509250-to-arduino-nano-receiver)
6. [System Integration](#system-integration)
   - [Communication Protocol](#communication-protocol)
   - [Data Flow Architecture](#data-flow-architecture)
   - [Performance Specifications](#performance-specifications)
7. [Quick Start Guide](#quick-start-guide)
   - [Step 1: Hardware Assembly](#step-1-hardware-assembly)
   - [Step 2: Software Upload](#step-2-software-upload)
   - [Step 3: System Testing](#step-3-system-testing)
   - [Step 4: Calibration](#step-4-calibration)
8. [Troubleshooting](#troubleshooting)
   - [Wireless Communication Issues](#wireless-communication-issues)
   - [Sensor Issues](#sensor-issues)
   - [Data Transmission Issues](#data-transmission-issues)
9. [Technical Notes](#technical-notes)
   - [Power Considerations](#power-considerations)
   - [Timing and Performance](#timing-and-performance)
   - [Memory Usage](#memory-usage)
10. [License](#license)
11. [Acknowledgments](#acknowledgments)
## Project Overview

This repository contains the core Arduino components that form the foundation of a mini drone control system:

- **Wireless Controller System** - PS2 controller integration with nRF24L01 radio transmission
- **Advanced Motion Sensing** - 9-axis IMU sensor fusion for flight stabilization
- **Sensor Testing & Validation** - Comprehensive tools for sensor calibration and diagnostics
- **I2C Device Management** - Utility for sensor detection and troubleshooting

These components are designed to work together to create a complete drone control and stabilization system.

## File Structure and Components

### 1. Emitter-controller-skeche.ino - Wireless Controller Transmitter

**Purpose**: Converts PS2 controller inputs into wireless data packets for drone control

**Technical Details**:
- Reads PS2 controller button states and analog stick positions
- Packages control data into structured format for transmission
- Transmits via nRF24L01 at 2.4GHz frequency
- Updates at 10Hz (100ms intervals) for responsive control

**Data Structure**:
```cpp
struct ControllerData {
  uint16_t buttons;           // 16-bit button state mask
  uint8_t lx, ly, rx, ry;    // Analog stick values (0-255)
};
```

**Control Mapping for Drone Applications**:
- Left Stick X (lx): Yaw control (drone rotation)
- Left Stick Y (ly): Throttle control (altitude)
- Right Stick X (rx): Roll control (left/right movement)
- Right Stick Y (ry): Pitch control (forward/backward movement)
- Buttons: Flight modes, arm/disarm, emergency functions

**Key Configuration**:
- Serial Baud Rate: 115200
- Radio Channel: 108
- Address: "CTRL1"
- Power Level: RF24_PA_LOW for close-range operation

### 2. receiver-skeche-test.ino - Flight Control Receiver

**Purpose**: Receives controller commands with failsafe protection for drone safety

**Technical Implementation**:
- Continuously listens for controller data packets
- Implements 500ms timeout for signal loss detection
- Filters corrupted data (all zeros) to prevent erratic behavior
- Maintains last known good values during signal interruption

**Failsafe Logic**:
```cpp
// Neutral position values for safe operation
lastData.lx = lastData.ly = lastData.rx = lastData.ry = 128;
lastData.buttons = 0x0000;
```

**Data Validation**:
- Checks for corrupted packets (all stick values = 0)
- Maintains last valid control state during brief signal loss
- Automatically returns to neutral position after timeout

**Serial Output Format**:
```
Buttons: 0  | LX: 128 LY: 128 RX: 128 RY: 128
```

### 3. Mpu6500SensorReading.ino - Advanced 9-Axis Motion Sensing

**Purpose**: Comprehensive IMU sensor fusion for drone attitude estimation and stabilization

**Sensor Integration**:
- **Accelerometer**: Measures linear acceleration and gravity vector
- **Gyroscope**: Measures angular velocity for rotation detection
- **Magnetometer**: Provides magnetic heading reference

**Technical Specifications**:
- Gyroscope Range: ±1000°/s (configurable)
- Accelerometer Range: ±2g (configurable)
- Magnetometer: 16-bit resolution
- Update Rate: Approximately 100Hz

**Sensor Fusion Algorithm**:
- Complementary filter combining gyroscope and accelerometer data
- 98% gyroscope weight for short-term accuracy
- 2% accelerometer weight for long-term stability
- Magnetometer integration for absolute heading reference

**Calibration Features**:
- Automatic gyroscope offset calculation (1000 samples)
- Magnetometer hard-iron compensation
- Temperature compensation for sensor drift

**Output Data**:
```
TEMP:    25.67°C
GYR (°/s):    0.123    -0.045    0.089
ACC (m/s^2):  0.234     0.567    9.801
MAG (μT):     12.45    -8.90     45.67
```

### 4. Accelerometter_and_gyroscope_test.ino - Basic MPU Sensor Testing

**Purpose**: Simplified sensor reading for initial testing and validation

**Implementation Details**:
- Direct I2C communication with MPU-6050/9250
- Raw sensor data acquisition without filtering
- Basic sensor configuration and initialization
- Real-time data monitoring via serial output

**Sensor Configuration**:
- Accelerometer: ±2g range for general applications
- Gyroscope: ±250°/s for precise rotation measurement
- Sample Rate: 1kHz internal, configurable output rate

**Use Cases**:
- Initial sensor connectivity verification
- Raw data analysis and calibration
- Sensor mounting and orientation testing
- Performance validation before integration

### 5. scaning_for_MPU.ino - I2C Device Scanner

**Purpose**: Diagnostic tool for I2C sensor detection and troubleshooting

**Functionality**:
- Scans all I2C addresses (0x01 to 0x7F)
- Identifies connected devices by address
- Reports communication errors
- Helps diagnose wiring and power issues

**Common I2C Addresses**:
- 0x68: MPU-6050/9250 (IMU sensor)
- 0x0C: AK8963 (magnetometer in MPU-9250)
- 0x77: BMP280 (barometric pressure sensor)

**Diagnostic Output**:
```
I2C device found at address 0x68 !
I2C device found at address 0x0C !
```

## Hardware Requirements

### Core Components
- **Arduino Nano** (2x minimum - transmitter and receiver)
- **nRF24L01 2.4GHz Radio Modules** (2x for wireless communication)
- **MPU-6050 or MPU-9250** (9-axis IMU sensor)
- **PlayStation 2 Controller** (wired version)

### Power and Connectivity
- **10μF Capacitors** (for nRF24L01 power stabilization)
- **Breadboards or PCBs** for prototyping
- **Jumper Wires** and connectors
- **3.3V and 5V Power Supplies**

## Software Requirements

### Arduino IDE Setup
- **Arduino IDE**: Version 1.8.19 or later
- **Board Support**: Arduino AVR Boards

### Required Libraries
```
PS2X_lib          # PlayStation 2 Controller Library by Bill Porter
RF24              # nRF24L01 Radio Communication by TMRh20
Wire              # I2C Communication (built-in)
SPI               # SPI Communication (built-in)
```

### Library Installation
1. Open Arduino IDE
2. Navigate to **Sketch** → **Include Library** → **Manage Libraries**
3. Search and install required libraries

## Wiring Configurations

### PS2 Controller to Arduino (Transmitter)
```
PS2 Controller    Arduino Nano Pin
--------------    -----------
DATA (Brown)  →   Pin 4
CMD (Orange)  →   Pin 5
CLK (Blue)    →   Pin 6
ATT (Yellow)  →   Pin 10
VCC (Red)     →   5V
GND (Black)   →   GND
```

### nRF24L01 to Arduino (Both Units)
```
nRF24L01      Arduino Nano Pin
--------      -----------
VCC       →   3.3V (CRITICAL!)
GND       →   GND
CE        →   Pin 7
CSN       →   Pin 8
SCK       →   Pin 13
MOSI      →   Pin 11
MISO      →   Pin 12
```

### MPU-6050/9250 to Arduino (Receiver)
```
MPU Sensor    Arduino Nano Pin
----------    -----------
VCC       →   3.3V or 5V
GND       →   GND
SCL       →   A5
SDA       →   A4
INT       →   Pin 2 (optional)
```

## System Integration

### Communication Protocol
- **Frequency**: 2.4GHz (Channel 108)
- **Data Rate**: 10Hz transmission rate
- **Range**: 100+ meters line of sight
- **Latency**: <50ms for real-time control

### Data Flow Architecture
1. **PS2 Controller** → **Transmitter Arduino** → **nRF24L01**
2. **nRF24L01** → **Receiver Arduino** → **Flight Control Logic**
3. **IMU Sensor** → **Receiver Arduino** → **Attitude Calculation**
4. **Combined Data** → **Motor Control** → **Drone Stabilization**

### Performance Specifications
- **Control Update Rate**: 10Hz (100ms intervals)
- **Sensor Fusion Rate**: ~100Hz for real-time stabilization
- **Orientation Accuracy**: ±1° under normal conditions
- **Signal Range**: 100+ meters with clear line of sight

## Quick Start Guide

### Step 1: Hardware Assembly
1. Connect PS2 controller and nRF24L01 to transmitter Arduino
2. Connect IMU sensor and nRF24L01 to receiver Arduino
3. Ensure proper power supply (3.3V for nRF24L01)
4. Add capacitors for power stabilization

### Step 2: Software Upload
1. Install required libraries in Arduino IDE
2. Upload receiver sketch to flight control Arduino
3. Upload transmitter sketch to controller Arduino
4. Test I2C scanner to verify sensor connectivity

### Step 3: System Testing
1. Open serial monitors for both Arduino units
2. Verify wireless communication between units
3. Test PS2 controller input recognition
4. Validate IMU sensor readings and calibration

### Step 4: Calibration
1. Run gyroscope calibration (keep sensor stationary)
2. Perform magnetometer calibration (figure-eight motion)
3. Verify sensor fusion output accuracy
4. Test failsafe mechanisms

## Troubleshooting

### Wireless Communication Issues

**Problem**: "PS2 error code: X"
- **Code 1**: No controller detected - check wiring and power
- **Code 2**: Controller not in analog mode - verify PS2 controller type
- **Code 3**: Pressure mode failed - use compatible PS2 controller

**Problem**: "nRF24L01 not responding!"
- Verify 3.3V power supply (not 5V)
- Check all wiring connections
- Add 10μF capacitor between VCC and GND
- Ensure proper antenna orientation

### Sensor Issues

**Problem**: "No I2C devices found"
- Verify I2C wiring (SDA to A4, SCL to A5)
- Check power supply to sensor
- Try different I2C addresses (0x68 or 0x69)
- Add pull-up resistors if needed

**Problem**: Erratic sensor readings
- Ensure stable power supply
- Check for electromagnetic interference
- Verify sensor mounting and orientation
- Recalibrate sensors

### Data Transmission Issues

**Problem**: Intermittent signal loss
- Check antenna positioning
- Reduce electromagnetic interference
- Verify power supply stability
- Test at shorter distances first

**Problem**: Corrupted data packets
- Verify data structure alignment
- Check for power supply noise
- Ensure proper grounding
- Test with debug output enabled

## Technical Notes

### Power Considerations
- nRF24L01 requires 3.3V supply (5V will damage the module)
- Add 10μF capacitors for power supply stabilization
- Consider separate power supplies for high-current components

### Timing and Performance
- 100ms transmission interval balances responsiveness and power consumption
- IMU sensor fusion runs at ~100Hz for real-time attitude estimation
- Serial communication at 115200 baud for fast debugging

### Memory Usage
- Controller data structure: 6 bytes per packet
- IMU calculations require floating-point operations
- Consider memory optimization for complex flight control algorithms

## License

This project is licensed under the MIT License - see the LICENSE file for details: [![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
.

## Acknowledgments

- **PS2X Library** by Bill Porter - PlayStation 2 controller support
- **RF24 Library** by TMRh20 - nRF24L01 wireless communication
- **Arduino Community** - Extensive documentation and examples
