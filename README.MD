This is an ESP32-based smart access control terminal developed for the **Embedded & IoT Challenge**, the challenge is given by Electronics Club of IIT Guwahati. The system provides secure PIN-based authentication with role-based access control, cloud synchronization, offline logging , and automatic recovery from network failures using a non-blocking finite state machine architecture.The whole system is successfully simulated on wokwi simulator.


## Features offered by the Project

### Local Validation
* 4×4 Matrix Keypad PIN Entry
* Role-Based Access Control (RBAC)
* PIN masking on 16×2 I2C LCD
* Backspace support
* Input timeout handling (7 seconds)
* Green LED indication for successful authentication
* Red LED indication for failed authentication
* Buzzer feedback
* Security lockout after three consecutive failed attempts
* Fully non-blocking implementation using `millis()'

### Cloud Synchronization
* Wi-Fi connectivity (Wokwi-GUEST)
* Automatic NTP time synchronization which requires wifi for initial synchronization
* JSON payload generation using ArduinoJson
* HTTP POST requests for cloud logging
* Webhook/HTTP endpoint integration
* Automatic Wi-Fi reconnection

### Offline Queue Management
* Stores access logs locally using SPIFFS
* Maximum offline queue size of 10 logs
* Automatic synchronization when network connectivity is restored
* Clears successfully uploaded logs from local storage

### Emergency Override
* Hardware interrupt based emergency switch
* Immediate bypass of lockout state
* Instant emergency access handling using ISR

### Software Architecture
* Modular programming
* Switch-case finite state machine
* Separate functions for each subsystem
* Non-blocking execution (No `delay()`)

## Hardware Components
* ESP32 DevKit V1
* 4×4 Matrix Keypad
* 16×2 I2C LCD
* Green LED
* Red LED
* Active Buzzer
* Push Button (Emergency Override)

## Software Stack
* Arduino IDE / Wokwi Simulator
* ESP32 Arduino Core
* WiFi Library
* HTTPClient
* ArduinoJson
* SPIFFS
* LiquidCrystal_I2C
* Keypad Library

## JSON Log Format

json
{
  "device_id":"ESP32_GATE_01",
  "pin":"1234",
  "role":"Admin",
  "status":"Granted",
  "timestamp":"2026-07-10 18:30:15",
}
