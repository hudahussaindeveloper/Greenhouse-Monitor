# Smart Greenhouse Monitoring System

A Qt-based simulation of a greenhouse monitoring system with 20 environmental zone sensors.

## Features

- 20-zone environmental monitoring
- Automated baseline calculation and calibration cycles
- Real-time sensor data visualization
- Session management (start, pause, resume, stop)
- Session logging with timestamps
- Battery management simulation
- Date/time configuration
- PC log export interface

## Building

1. Open `GreenhouseMonitor.pro` in Qt Creator
2. Configure project with your Qt kit
3. Build and Run (Ctrl+R)

## Usage

1. Click the power button to turn on the system
2. Use Up/Down buttons to navigate menus
3. Use the play button to select options
4. Start a new monitoring session from the main menu

## Controls

- **Power**: Turn system on/off
- **Home**: Return to main menu
- **Up/Down**: Navigate menus
- **Play**: Select/confirm
- **Pause**: Pause current session

## Test Controls (Right Panel)

- **onCharge/onBattery**: Toggle power source
- **contactLost/contactFound**: Simulate sensor connection issues
- **Connect PC/Disconnect PC**: View/clear detailed logs
