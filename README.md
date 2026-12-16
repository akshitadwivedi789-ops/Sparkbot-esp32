# Sparkbot

A multifunctional ESP32-based embedded application featuring an
interactive touchscreen interface, wireless communication, system
diagnostics, productivity tools and persistent storage.

## Overview

Sparkbot is a personal embedded systems project designed to integrate
multiple hardware and software functionalities into a single
interactive device.

The application uses a state-machine-based navigation system to
manage different operating modes, combining graphical interfaces,
wireless networking, real-time interaction and local data storage.

## Features

- Interactive touchscreen interface
- Animated facial expressions with six selectable face modes
- State-machine-based application navigation
- Focus and break timers
- System diagnostics and memory monitoring
- Wi-Fi and Bluetooth Low Energy scanning
- RSSI sorting and graphical visualisation
- ESP-NOW communication with external devices
- Interactive drawing animations
- Guided relaxation and attention exercises
- Embedded retro games
- Web-based note submission
- Persistent storage using NVS
- Application usage tracking

## Operating Modes

### Face

Displays animated facial expressions with partial screen redraws
and periodic blinking. Facial expressions can be customised
through the settings interface.

### Focus

Implements a 25-minute focus timer followed by a five-minute
break timer, with completed session tracking.

### Terminal

Provides access to system diagnostics and wireless network
information.

- CPU frequency
- System uptime
- Available heap memory
- Minimum available heap memory
- BLE device discovery
- Wi-Fi network discovery
- RSSI sorting and signal strength visualisation

### Create

Provides an interactive graphical environment using
touch-triggered drawing animations.

### Stress

Provides guided breathing animations and engineering-themed
attention exercises through an interactive interface.

### Project

Provides an interactive debugging checklist for hardware
and software development.

### Retro

Contains two embedded games:

- Obstacle avoidance platformer
- Pong-style paddle game

Both games implement movement, collision detection and
score tracking.

### Settings

Provides access to:

- Application usage statistics
- Facial expression customisation
- ESP-NOW remote control interfaces

### Notes

Hosts an embedded HTTP server that allows users to submit
notes through a browser connected to Sparkbot's Wi-Fi
access point.

Received notes are displayed on the touchscreen and
stored in non-volatile memory.

## Tech Stack

- C++
- ESP32
- Arduino Framework
- PlatformIO
- TFT_eSPI
- XPT2046 Touchscreen
- SPI
- Wi-Fi
- Bluetooth Low Energy
- ESP-NOW
- HTML, CSS and JavaScript
- HTTP WebServer
- Preferences and NVS

## System Architecture

Touchscreen Input → Mode Controller → Application Logic → TFT Display

The application also integrates the following subsystems:

- Wireless communication
- Embedded web server
- Persistent storage
- System diagnostics
- Timer-based execution
- Graphical rendering

An enumeration-based state machine manages navigation between
application modes. Timing operations use millis() alongside
blocking delays for selected animations and operations.

## Repository Structure

```text
Sparkbot/
├── src/
│   └── main.cpp
├── platformio.ini
├── .gitignore
└── README.md
```

## Hardware Requirements

- ESP32 development board
- 480x320 TFT display
- XPT2046-compatible touchscreen
- USB connection for programming and power

Additional ESP32 devices are required to use the ESP-NOW
remote control interfaces.

## Configuration

Before uploading the firmware:

- Configure TFT_eSPI for the display driver and hardware connections.
- Adjust touchscreen calibration values if required.
- Configure the Wi-Fi access point password.
- Replace the placeholder ESP-NOW receiver MAC address
  with the address of the intended receiver device.

Hardware-specific configuration may vary depending on
the development board and display module.

## Build and Run

1. Open the project using PlatformIO.
2. Install the required library dependencies.
3. Configure the display and touchscreen hardware.
4. Update the wireless configuration.
5. Connect the ESP32 development board.
6. Build and upload the firmware.

The serial monitor operates at a baud rate of 115200.

## Project Objectives

- Develop an interactive embedded application from scratch.
- Explore graphical interface development on microcontrollers.
- Implement state-machine-based application navigation.
- Integrate wireless communication with embedded hardware.
- Explore persistent storage and application state management.
- Implement interactive animations and game mechanics.
- Combine embedded systems and web development within
  a single application.

## Development Status

Sparkbot is an experimental personal embedded systems project.

The implementation prioritises functionality, hardware-software
integration and exploration of embedded development concepts
rather than production-level architecture.

Current limitations include:

- Monolithic source code structure
- Hardware-specific display coordinates and touch calibration
- Blocking operations during selected animations and network scans
- Wireless mode switching affecting access point availability
- Limited authentication and input validation for the notes server
- Incomplete Snake and CheckIn interfaces

The notes server and wireless control interfaces are intended
for experimental use in a trusted local environment.

Future development may include modularisation, improved
rendering performance, non-blocking execution, expanded
persistent storage and additional application features.
