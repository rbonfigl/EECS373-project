# Motorized Marble Maze

An interactive embedded systems project developed for EECS 373 at the University of Michigan. The system features a two-axis motorized marble maze with manual and autonomous gameplay modes.

## Features

- **Manual Mode:** Tilt the maze using a handheld IMU controller.
- **Autonomous Mode:** Automatically navigate the marble using camera-based tracking, grid-based navigation, and stuck-ball recovery.
- **LCD Interface:** Displays the menu, real-time marble position, countdown timer, and game results.
- **Audio:** Interrupt-driven background music and victory/defeat sound effects.
- **Calibration:** User-controlled maze leveling between games.

## Hardware

- Infineon XMC4700 (ARM Cortex-M4)
- BNO055 IMU
- Pixy2 camera
- Two stepper motors and motor drivers
- ILI9488 TFT LCD
- External powered speakers
- Push-button controls

## Software

- Embedded C
- Infineon ModusToolbox
- I2C and SPI communication
- GPIO and DAC peripherals
- Timer interrupts and SysTick scheduling
- Finite-state machine architecture
- Sensor filtering and autonomous navigation algorithms

## Gameplay

| Mode | Time Limit | Control Method |
|---|---|---|
| Manual | 30 seconds | IMU controller |
| Autonomous | 60 seconds | Pixy2 camera and navigation algorithm |

## Development

Developed using ModusToolbox and the XMC4700 Relax Kit.

## Course

University of Michigan — EECS 373: Introduction to Embedded System Design, Fall 2026.
