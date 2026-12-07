#include <HardwareSerial.h>
#include <FastIMU.h>
#include <Wire.h>

#define TF_RX 4         
#define TF_TX 5         
#define BUZZER_PIN 18   
#define SDA_PIN 8
#define SCL_PIN 9

// --- TUNING PARAMETERS ---
#define DIST_THRESHOLD 15    // cm change
float vibration_limit = 0.8; // Increased for bikes
float base_z = 1.0;          // Will be set during calibration
#define IMU_ADDR 0x68

HardwareSerial LiDAR(1);
MPU9250 IMU;                 
calData calib = { 0 };
AccelData accelData;

int lastDistance = 0;

void setup() {
  Serial.begin(115200);
  LiDAR.begin(115200, SERIAL_8N1, TF_RX, TF_TX);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  if (IMU.init(calib, IMU_ADDR) != 0) {
    Serial.println("IMU Init Failed!");
  }

  // --- AUTO CALIBRATION ---
  Serial.println("KEEP BIKE STILL - CALIBRATING...");
  delay(1000);
  float sumZ = 0;
  for(int i=0; i<100; i++) {
    IMU.update();
    IMU.getAccel(&accelData);
    sumZ += accelData.accelZ;
    delay(10);
  }
  base_z = sumZ / 100.0; // Learn the exact "stationary" G-force
  Serial.print("Calibration Complete. Base Z: "); Serial.println(base_z);

  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  IMU.update();
  IMU.getAccel(&accelData);

  // Calculate jolt based on calibrated base
  float zJolt = abs(accelData.accelZ - base_z); 

  if (LiDAR.available() >= 9) {
    if (LiDAR.read() == 0x59 && LiDAR.read() == 0x59) {
      int dist_L = LiDAR.read();
      int dist_H = LiDAR.read();
      int currentDist = dist_L + (dist_H << 8);
      for(int i=0; i<5; i++) LiDAR.read(); 

      if (currentDist > 0 && currentDist < 1200) {
        int delta = abs(currentDist - lastDistance);

        // --- DATA PLOTTING (Use Serial Plotter) ---
        // Blue Line: Distance, Red Line: Jolt (scaled up for visibility)
        Serial.print(currentDist); 
        Serial.print(","); 
        Serial.println(zJolt * 100); 

        // --- FILTER LOGIC ---
        if (lastDistance > 0 && delta >= DIST_THRESHOLD) {
          if (zJolt < vibration_limit) {
            // REAL ANOMALY
            triggerAlert();
          } else {
            // IGNORED - BIKE IS VIBRATING
          }
        }
        lastDistance = currentDist;
      }
    }
  }
}

void triggerAlert() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(150); 
  digitalWrite(BUZZER_PIN, LOW);
}