# Dual-Mode Smart Tachometer with Real-Time Graphing & Overspeed Alert

An Arduino Uno-based contactless digital tachometer featuring a 1.3" SH1106 OLED display, real-time 30-second RPM graphing, and an automated safety alert system for both slow-speed and overspeed conditions.

## Features
* **Contactless RPM Measurement:** Uses an IR sensor with hardware interrupt (`FALLING`) and a 25ms software debounce filter for accurate, noise-free readings.
* **Dual Display Modes:**
  * **Live Mode:** Shows real-time RPM, Peak/Max RPM, and a live speed progress bar.
  * **30s Graph Mode:** Plots a real-time 30-second scrolling line graph of RPM fluctuations.
* **Safe Speed Range Alerts (500 – 1500 RPM):**
  * **Normal (500–1500 RPM):** Green LED ON, live speed bar active.
  * **Slow Speed (< 500 RPM):** Red LED + Buzzer alert with `! WARNING: SLOW SPEED !`.
  * **Overspeed (> 1500 RPM):** Red LED + Buzzer alert with `! WARNING: OVERSPEED !`.
* **Two-Button Control:**
  * **Button 1 (D4):** Start / Reset & Standby toggle.
  * **Button 2 (D3):** Switch between Live Mode and 30s Graph Mode.

## Hardware Components
* Arduino Uno (ATmega328P)
* 1.3" I2C OLED Display (SH1106)
* IR Obstacle/Speed Sensor Module
* 2x Tactile Push Buttons
* 1x Green LED, 1x Red LED (with 220Ω resistors)
* 1x Active Buzzer
* Breadboard & Jumper Wires

## Pin Configuration
| Component | Component Pin | Arduino Uno Pin |
| :--- | :--- | :--- |
| **1.3" OLED Display** | VCC / GND | 5V / GND |
| **1.3" OLED Display** | SDA / SCL | A4 / A5 |
| **IR Sensor** | VCC / GND / OUT | 5V / GND / D2 |
| **Button 1 (Start/Reset)** | Pin 1 / Pin 2 | D4 / GND |
| **Button 2 (Mode Switch)** | Pin 1 / Pin 2 | D3 / GND |
| **Green LED** | Anode (+) / Cathode (-) | D5 / GND |
| **Red LED** | Anode (+) / Cathode (-) | D6 / GND |
| **Buzzer** | Positive (+) / Negative (-) | D7 / GND |

## Setup & Upload (PlatformIO)
1. Clone this repository and open the folder in **VS Code** with the **PlatformIO** extension installed.
2. Required libraries (configured automatically via `platformio.ini`):
   * `adafruit/Adafruit GFX Library`
   * `adafruit/Adafruit SH110X`
3. Connect the Arduino Uno via USB and click **Upload** in PlatformIO.
