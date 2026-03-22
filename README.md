# AeroPoint

A DIY wearable Bluetooth mouse. Control your computer with hand gestures and fingertip clicks using an ESP32 and an MPU6050 sensor.

## What You Need
* **ESP32** Microcontroller
* **MPU6050** Gyroscope/Accelerometer
* **16x2 I2C LCD** Screen
* **Fingertip Contacts** (Copper tape or metal thimbles)
* **Portable Power** (Small USB bank or battery)

## Wiring
**Sensor & Screen (I2C Bus):**
* VCC -> 3.3V or 5V (Check your parts)
* GND -> GND
* SDA -> GPIO 21
* SCL -> GPIO 22

**Finger Clicks:**
* Thumb (Base) -> GND
* Index Finger (Left Click) -> GPIO 13
* Middle Finger (Right Click) -> GPIO 14

## Setup & Installation
1. Install the Arduino IDE and the ESP32 board package.
2. Install these libraries via the Library Manager:
   * `Adafruit MPU6050`
   * `Adafruit Unified Sensor`
   * `ESP32 BLE Mouse` (by T-vK)
   * `LiquidCrystal I2C` (by Frank de Brabander)
3. Upload `AeroPoint.ino` to your ESP32.

## How to Use It
1. **Power On:** Keep your hand perfectly flat and still for 2 seconds while the screen says "Calibrating."
2. **Connect:** Open your computer's Bluetooth menu and pair with "CyberGlove".
3. **Move:** Tilt your wrist to move the cursor. (The math automatically compensates for the angle of your hand).
4. **Click:** Tap your index or middle finger to your thumb. 
