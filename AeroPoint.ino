#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BleMouse.h>
#include <LiquidCrystal_I2C.h> 

Adafruit_MPU6050 mpu;
LiquidCrystal_I2C lcd(0x27, 16, 2); 
BleMouse bleMouse("AeroPoint", "AeroPoint", 100); 

// --- ADVANCED TUNING DASHBOARD ---
float baseSensitivity = 20.0; 
float deadzone = 0.03;        
float smoothing = 0.20;       

// Calibration Offsets
float gyroOffsetX = 0;
float gyroOffsetY = 0;
float gyroOffsetZ = 0;

float smoothedX = 0;
float smoothedY = 0;

// --- BUTTON PINS ---
int leftClick = 13;
int rightClick = 14; // --- NEW: Right Click Pin! ---

bool wasConnected = false;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10); 

  pinMode(leftClick, INPUT_PULLUP);
  pinMode(rightClick, INPUT_PULLUP); // --- NEW: Set up the right click pin ---

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); 
  lcd.print("CyberGlove Init");

  if (!mpu.begin()) {
    Serial.println("ERROR: Could not find MPU6050!");
    lcd.setCursor(0, 1);
    lcd.print("MPU6050 ERROR!");
    while (1) { delay(10); } 
  }
  
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_10_HZ); 

  // --- AUTO CALIBRATION ROUTINE ---
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Keep Still...");
  lcd.setCursor(0, 1);
  lcd.print("Calibrating");

  Serial.println("KEEP SENSOR PERFECTLY STILL! Calibrating in 2 seconds...");
  delay(2000);
  Serial.println("Calibrating...");
  
  for (int i = 0; i < 200; i++) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    gyroOffsetX += g.gyro.x;
    gyroOffsetY += g.gyro.y;
    gyroOffsetZ += g.gyro.z;
    delay(10);
  }
  
  gyroOffsetX /= 200.0;
  gyroOffsetY /= 200.0;
  gyroOffsetZ /= 200.0;
  Serial.println("Calibration complete!");
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ready to Pair!");
  
  bleMouse.begin();
  Serial.println("Bluetooth started.");
}

void loop() {
  int leftButtonState = digitalRead(leftClick);
  int rightButtonState = digitalRead(rightClick); // --- NEW: Read right click state ---

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  bool isConnected = bleMouse.isConnected();

  // --- LCD State Management ---
  if (isConnected && !wasConnected) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Status: LINKED");
    lcd.setCursor(0, 1);
    lcd.print("Device: Cyberdeck");
    wasConnected = true;
  } 
  else if (!isConnected && wasConnected) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Status: PAIRING");
    lcd.setCursor(0, 1);
    lcd.print("Waiting...");
    wasConnected = false;
  }

  // --- MOUSE MOVEMENT & CLICK LOGIC ---
  if (isConnected) {
    
    // --- UPDATED: Left Click Logic ---
    if (leftButtonState == LOW) {
      bleMouse.press(MOUSE_LEFT);
    } else {
      bleMouse.release(MOUSE_LEFT);
    }

    // --- NEW: Right Click Logic ---
    if (rightButtonState == LOW) {
      bleMouse.press(MOUSE_RIGHT);
    } else {
      bleMouse.release(MOUSE_RIGHT);
    }
    
    // 1. SWAPPED AXES: Yaw is now x, Pitch is now z 
    float gyroYaw = g.gyro.x - gyroOffsetX; 
    float gyroPitch = g.gyro.z - gyroOffsetZ; 

    // 2. SWAPPED TILT: Gravity now acts on z and x
    float rollAngle = atan2(a.acceleration.z, a.acceleration.x); 

    // Apply the 2D Rotation Matrix
    float rawX = (gyroYaw * cos(rollAngle)) - (gyroPitch * sin(rollAngle));
    float rawY = (gyroYaw * sin(rollAngle)) + (gyroPitch * cos(rollAngle));

    // 3. Apply EMA Smoothing 
    smoothedX = (rawX * smoothing) + (smoothedX * (1.0 - smoothing));
    smoothedY = (rawY * smoothing) + (smoothedY * (1.0 - smoothing));

    float finalX = smoothedX;
    float finalY = smoothedY;

    // 4. Apply the Micro-Deadzone
    if (abs(finalX) < deadzone) finalX = 0;
    if (abs(finalY) < deadzone) finalY = 0;

    // 5. MOUSE ACCELERATION (Non-linear curve)
    finalX = finalX * abs(finalX);
    finalY = finalY * abs(finalY);

    // 6. Final output mapping
    int moveX = constrain((int)(finalX * baseSensitivity), -127, 127);
    int moveY = constrain((int)(finalY * baseSensitivity), -127, 127);

    // 7. Send data 
    if (moveX != 0 || moveY != 0) {
      bleMouse.move(-moveX, -moveY); 
    }
  }

  delay(15); 
}
