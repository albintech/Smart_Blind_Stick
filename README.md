# Smart_Blind_Stick
IoT-based Smart Blind Stick using ESP32-S3, GPS, 4G LTE, ultrasonic sensors, and fall detection
## Overview

The Smart Blind Stick is an IoT-based assistive mobility system designed to improve the safety and independent mobility of visually impaired individuals. The system uses multiple ultrasonic sensors to detect obstacles in the front, left, and right directions. An MPU6050 sensor is used for tilt and fall detection, while a GPS module provides real-time location information. The A7670C 4G LTE module enables cellular communication, emergency SMS alerts, and cloud data transmission. Directional vibration motors provide haptic feedback to alert the user about nearby obstacles.

## Components Used

- ESP32-S3 Development Board
- SIMCom A7670C 4G LTE Module
- NEO-6M / NEO-M8N GPS Module
- MPU6050 Accelerometer and Gyroscope
- JSN-SR04T Waterproof Ultrasonic Sensor
- Grove Ultrasonic Sensors ×2
- Vibration Motors ×3
- NPN Transistors for Motor Driving
- Li-ion Battery Pack
- Voltage Divider

## Features

- Multi-directional obstacle detection
- Front, left, and right obstacle monitoring
- Directional vibration feedback
- Real-time tilt detection
- Fall detection
- GPS location tracking
- Emergency SMS notification
- 4G cellular communication using A7670C
- Battery voltage monitoring
- Cloud data transmission capability
- Outdoor location tracking

## Software Used

- Arduino IDE
- ESP32 Arduino Core
- TinyGPSPlus Library
- Wire / I2C Communication
- HardwareSerial / UART Communication
- Git
- GitHub

## Project Flow

Ultrasonic Sensors  
↓  
ESP32-S3  
↓  
Distance Analysis  
↓  
Obstacle Detected?  
↓  
Yes  
↓  
Corresponding Vibration Motor ON  
↓  
User Receives Directional Warning  

MPU6050  
↓  
Tilt and Motion Analysis  
↓  
Fall / Critical Tilt Detected?  
↓  
Yes  
↓  
GPS Location Acquisition  
↓  
A7670C 4G Module  
↓  
Emergency SMS  
↓  
Caretaker Receives Alert  

GPS Module  
↓  
Location Data  
↓  
ESP32-S3  
↓  
A7670C 4G  
↓  
Cloud / Remote Monitoring

## Working Principle

The ultrasonic sensors continuously measure the distance between the blind stick and nearby obstacles. The ESP32-S3 analyzes the sensor readings and activates the appropriate vibration motor based on the obstacle direction.

The MPU6050 continuously monitors acceleration and angular motion. When a dangerous tilt or potential fall condition is detected, the ESP32-S3 initiates the emergency response.

The GPS module provides the current latitude and longitude. The A7670C 4G LTE module provides cellular communication and can send the location information to a designated caretaker through an emergency SMS.

## Hardware Communication

| Component | Communication / Interface |
|---|---|
| MPU6050 | I2C |
| GPS Module | UART |
| A7670C | UART |
| Ultrasonic Sensors | GPIO |
| Vibration Motors | GPIO through NPN Transistors |
| Battery Monitoring | ESP32-S3 ADC |

## Project Status

**Under Development**

Current development includes:

- Obstacle detection
- Directional vibration feedback
- GPS integration
- A7670C 4G communication
- Fall and tilt detection
- Emergency SMS
- Battery monitoring
- System integration and testing

## Future Improvements

- Live GPS tracking dashboard
- Firebase integration
- Google Maps location sharing
- Mobile application for caretakers
- Improved fall detection algorithm
- Voice-based alerts
- Low-battery notification
- AI-based obstacle detection
- Improved power management
- Compact and waterproof enclosure

## Safety Note

This project is an assistive technology prototype and should not be considered a replacement for professional mobility aids or other safety equipment. Sensor accuracy and emergency communication may vary depending on environmental conditions, GPS availability, cellular network coverage, and hardware configuration.

## Author

**Albin Paul**

**Project:** Smart Blind Stick  
**Category:** IoT / Embedded Systems / Assistive Technology  
**Platform:** ESP32-S3  
**Connectivity:** 4G LTE  
**Location Tracking:** GPS  
**Obstacle Detection:** Ultrasonic Sensors  
**Motion Detection:** MPU6050  
**Development Environment:** Arduino IDE
