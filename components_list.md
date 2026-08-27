# Smart Blind Stick: Bill of Materials and Technical Specifications

## 1. Abstract and System Overview
The Smart Blind Stick is an assistive Internet of Things mobility aid powered by the ESP32-S3 microcontroller. It integrates multi-directional obstacle detection, real-time fall detection, cellular telemetry, and Global Positioning System tracking to enhance navigation safety for visually impaired individuals.

---

## 2. Bill of Materials
The table below details the core hardware components and modules integrated into the system architecture.

| Item Identifier | Component Description | Function and Application |
| :--- | :--- | :--- |
| **MCU-01** | ESP32-S3 Development Board | Central processing unit and wireless communication core |
| **COM-01** | SIMCom A7670C Four-G Long-Term Evolution Module | Cellular telemetry, short message service alerts, and cloud data transmission (Jio Network) |
| **NAV-01** | NEO-6M or NEO-M8N Global Positioning System Module | Real-time geographical position tracking |
| **SEN-01** | MPU6050 Six-Axis Accelerometer and Gyroscope | Real-time spatial orientation, tilt measurement, and fall detection |
| **SEN-02** | Waterproof Ultrasonic Sensor (JSN-SR04T) | Forward-facing long-range obstacle detection |
| **SEN-03** | Grove Ultrasonic Sensors (Quantity of Two) | Lateral clearance monitoring for left and right trajectories |
| **ACT-01** | Haptic Vibration Motors (Quantity of Three) | Tactile feedback array driven via discrete Negative-Positive-Negative transistors |
| **PWR-01** | Lithium-ion Battery Pack and Voltage Divider | System power source with analog telemetry monitoring |

---

## 3. Microcontroller Pin Mapping Matrix
The following configuration defines the hardware pin allocation mapped to the ESP32-S3 microcontroller:

| Subsystem and Peripheral | Signal Line and Interface | ESP32-S3 General Purpose Input-Output Assignment |
| :--- | :--- | :--- |
| **SIMCom A7670C Cellular Module** | Universal Asynchronous Receiver-Transmitter Receive and Transmit | General Purpose Input-Output 15 (Receive) and General Purpose Input-Output 14 (Transmit) |
| **NEO-6M Global Positioning System Module** | Universal Asynchronous Receiver-Transmitter Receive and Transmit | General Purpose Input-Output 16 (Receive) and General Purpose Input-Output 17 (Transmit) |
| **JSN-SR04T Ultrasonic Sensor** | Trigger and Echo | General Purpose Input-Output 7 (Trigger) and General Purpose Input-Output 6 (Echo) |
| **Left Grove Ultrasonic Sensor** | Signal Line | General Purpose Input-Output 5 |
| **Right Grove Ultrasonic Sensor** | Signal Line | General Purpose Input-Output 4 |
| **MPU6050 Gyroscope** | Inter-Integrated Circuit Bus (Serial Data and Serial Clock) | General Purpose Input-Output 8 (Serial Data) and General Purpose Input-Output 9 (Serial Clock) |
| **Left Haptic Motor** | Transistor Gate Control | General Purpose Input-Output 1 |
| **Center Haptic Motor** | Transistor Gate Control | General Purpose Input-Output 12 |
| **Right Haptic Motor** | Transistor Gate Control | General Purpose Input-Output 13 |
| **Battery Management** | Analog-to-Digital Converter Analog Input | General Purpose Input-Output 11 |

---

## 4. Engineering Guidelines and Power Considerations

* **Logic Level Compatibility:** The ESP32-S3 operates exclusively on 3.3-volt logic. All 5-volt peripheral outputs, such as the ultrasonic echo signal line, must interface through a proper voltage divider network to prevent permanent pin damage.
* **Power Distribution Architecture:** The A7670C cellular modem exhibits high transient current spikes during network registration and data transmission. It requires an independent, stable power supply, recommending a minimum of 5 volts at 2 amperes via a dedicated buck converter isolated from the microcontroller internal 3.3-volt regulator rail.
* **Signal Integrity and Grounding:** To eliminate ground loops, electromagnetic interference, and serial communication packet corruption, a unified common ground topology must be maintained across all system modules, sensors, and power domains.