# Vehicle Safety System with GPS Tracking

An intelligent safety system for vehicles that monitors alcohol consumption, driver drowsiness, seatbelt status, and sends GPS-based alerts via GSM when violations are detected.

## 🚗 Features

- **Alcohol Detection**: Monitors alcohol levels using MQ3 sensor to prevent drunk driving
- **Drowsiness Detection**: Uses IR sensor to detect driver fatigue/closed eyes
- **Seatbelt Monitoring**: Ensures seatbelt is fastened before allowing ignition
- **GPS Tracking**: Real-time location tracking with TinyGPS module
- **GSM Alerts**: Automatic SMS alerts with GPS coordinates when safety violations occur
- **Buzzer Warning**: Audible alerts for safety violations
- **LCD Display**: Real-time status display of all sensors and system state
- **Motor Control**: Relay-based ignition cutoff system

## 🔧 Components Required

| Component | Quantity | Pin Connection |
|-----------|----------|----------------|
| Arduino Board (Uno/Nano) | 1 | - |
| 16x2 LCD Display | 1 | Pins 12,11,5,4,3,2 |
| MQ3 Alcohol Sensor | 1 | A0 |
| IR Sensor (for eye detection) | 1 | Pin 9 |
| Buzzer | 1 | Pin 13 |
| Relay Module | 1 | Pin 8 |
| Push Button (Seatbelt) | 1 | Pin 6 (INPUT_PULLUP) |
| SIM900 GSM Module | 1 | Pins 7,8 (SoftwareSerial) |
| GPS Module (NEO-6M) | 1 | Pins 0,1 (Serial) |
| 5V Power Supply | 1 | - |

## 📦 Libraries Required

Install the following libraries through Arduino Library Manager:

- **LiquidCrystal** - Built-in, for LCD display
- **TinyGPS** - By Mikal Hart, for GPS data parsing
- **SoftwareSerial** - Built-in, for GSM module communication
