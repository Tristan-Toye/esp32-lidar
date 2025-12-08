# IoT LiDAR Depth Sensing System

This project implements a real-time, wireless depth-sensing system. It captures 8x8 multizone ranging data from a VL53L5CX Time-of-Flight sensor using an ESP32, formats the data into a depth map grid, and streams it via MQTT to a C++ desktop client for visualization.

## 📖 Table of Contents
- [System Architecture](#system-architecture)
- [Why MQTT? (Communication Protocol)](#why-mqtt-communication-protocol)
- [Hardware Setup](#hardware-setup)
- [Firmware Installation (ESP32)](#firmware-installation-esp32)
- [Client Installation (Windows C++)](#client-installation-windows-c)
- [Troubleshooting](#troubleshooting)

---

## System Architecture

The system operates on a Publisher/Subscriber model divided into three layers:

1.  **Edge Layer (ESP32 + VL53L5CX):** * Captures 64-point depth data at 15Hz.
    * Uses an **Event-Driven** approach (Hardware Interrupts) to minimize CPU usage.
    * Formats data into a structured string payload.
2.  **Transport Layer (MQTT):**
    * Transmits payloads over WiFi to a public broker (`broker.emqx.io`).
3.  **Application Layer (C++ Client):**
    * A high-performance C++17 console application using the Paho MQTT library.
    * Subscribes to the data stream and renders the matrix in real-time.


---

## Why MQTT? (Communication Protocol)

We chose **MQTT (Message Queuing Telemetry Transport)** over HTTP or raw TCP/UDP for the following reasons:

### 1. Decoupling (Pub/Sub Model)
Unlike HTTP (Request/Response), MQTT allows the ESP32 to publish data without knowing if the desktop client is online. This makes the system robust; if the desktop app crashes, the ESP32 keeps working without hanging.

### 2. Low Overhead
MQTT headers are extremely small (minimum 2 bytes). For a system transmitting data 15 times per second (15Hz), this reduces network bandwidth usage significantly compared to the verbose headers of HTTP/REST.

### 3. Real-Time Performance
MQTT is designed for low-latency telemetry. By maintaining a persistent TCP connection, we avoid the "handshake overhead" of opening a new connection for every single data packet, ensuring smooth 15fps video-like data flow.

---

## Hardware Setup

### Components
* **Microcontroller:** ESP32 WROOM (DevKit V1)
* **Sensor:** SparkFun VL53L5CX (Time-of-Flight)
* **Connection:** I2C (Inter-Integrated Circuit)

### Pin Configuration
| Signal | VL53L5CX Pin | ESP32 Pin | Function |
| :--- | :--- | :--- | :--- |
| **VCC** | 3V3 | 3V3 | Power |
| **GND** | GND | GND | Ground |
| **SDA** | SDA | GPIO 21 | I2C Data |
| **SCL** | SCL | GPIO 22 | I2C Clock |
| **RST** | RST | **GPIO 12** | Sensor Reset (Anti-freeze) |
| **INT** | INT | **GPIO 23** | Data Ready Interrupt |

> **Note:** The Reset (RST) and Interrupt (INT) pins are critical for the reliability and speed of this specific implementation.

---

## Firmware Installation (ESP32)

This project was developed using the **Arduino IDE** for simplicity and ease of use.

### Option 1: Arduino IDE (Current Implementation)
1.  **Install Board Support:**
    * Go to `Tools` > `Board` > `Boards Manager`.
    * Search for **esp32** by Espressif Systems and install the latest version.
2.  **Install Libraries:**
    * Go to `Sketch` > `Include Library` > `Manage Libraries`.
    * Install **SparkFun VL53L5CX Arduino Library** (v1.0.3 or later).
    * Install **PubSubClient** by Nick O'Leary.
3.  **Configuration:**
    * Select your Board (e.g., `DOIT ESP32 DEVKIT V1`).
    * Set Upload Speed to **921600** (for faster uploads).
4.  **Upload:**
    * Connect the ESP32 via USB and click the **Upload** arrow.

### Option 2: VS Code + PlatformIO (Recommended for Scaling)
While the Arduino IDE is excellent for prototyping, for larger implementations or production environments, we recommend migrating to **Visual Studio Code** with the **PlatformIO** extension.

**Why?**
* **Dependency Management:** Libraries are defined in a `platformio.ini` file, ensuring every developer uses the exact same library versions automatically.
* **IntelliSense:** Superior code completion and error checking.
* **Debugging:** Allows for setting breakpoints and stepping through code (if using a hardware debugger).

---

---

## Client Installation (Windows C++)

The desktop client is written in C++17 and requires the **Eclipse Paho MQTT C++** library.

### Prerequisites
* Visual Studio 2022
* vcpkg (C++ Package Manager)

### Installation Steps
1.  **Install Library via vcpkg:**
    ```powershell
    .\vcpkg install paho-mqttpp3
    .\vcpkg integrate install
    ```
2.  **Visual Studio Configuration:**
    * Create a new **Empty Project (C++)**.
    * Set **C++ Language Standard** to `ISO C++17 Standard`.
    * Add `PAHO_MQTTPP_IMPORTS` to **Preprocessor Definitions**.
3.  **Build & Run:**
    * Compile the code.
    * **Important:** Copy `paho-mqtt3c.dll` and `paho-mqttpp3.dll` from your vcpkg bin folder to your project's `Debug` or `Release` folder (next to the `.exe`).

