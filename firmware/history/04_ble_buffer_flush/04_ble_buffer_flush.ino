#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>
#include <FastIMU.h>
#include <Wire.h>

#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

#define TF_RX 4         
#define TF_TX 5         
#define SDA_PIN 8       
#define SCL_PIN 9       
#define BUZZER_PIN 18   

#define DIST_THRESHOLD 15    
float vibration_limit = 0.8; 
#define IMU_ADDR 0x68

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;
HardwareSerial LiDAR(1);
MPU6500 IMU;                 
calData calib = { 0 };
AccelData accelData;
int lastDistance = 0;
float base_z = 1.0;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) { deviceConnected = true; }
    void onDisconnect(BLEServer* pServer) { 
        deviceConnected = false; 
        BLEDevice::startAdvertising(); 
    }
};

void setup() {
  Serial.begin(115200);
  LiDAR.begin(115200, SERIAL_8N1, TF_RX, TF_TX);
  Wire.begin(SDA_PIN, SCL_PIN, 100000); 
  delay(500);
  pinMode(BUZZER_PIN, OUTPUT);

  // FIXED TYPO: initz to init
  BLEDevice::init("POTHOLE_DETECTOR");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID, 
                      BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_READ
                    );
  pCharacteristic->addDescriptor(new BLE2902());
  pService->start();
  BLEDevice::startAdvertising();

  if (IMU.init(calib, IMU_ADDR) == 0) {
    float sumZ = 0;
    for(int i=0; i<100; i++) {
      IMU.update(); IMU.getAccel(&accelData);
      sumZ += accelData.accelZ; delay(5);
    }
    base_z = sumZ / 100.0;
  }
}

void loop() {
  IMU.update();
  IMU.getAccel(&accelData);
  float zJolt = abs(accelData.accelZ - base_z);

  if (LiDAR.available() >= 9) {
    if (LiDAR.read() == 0x59 && LiDAR.read() == 0x59) {
      int dist_L = LiDAR.read();
      int dist_H = LiDAR.read();
      int currentDist = dist_L + (dist_H << 8);
      for(int i=0; i<5; i++) LiDAR.read(); 

      Serial.print("Height_cm:"); Serial.print(currentDist);
      Serial.print(",");
      Serial.print("Jolt_Level:"); Serial.println(zJolt * 10); 

      if (currentDist > 5 && currentDist < 1200) { 
        int delta = abs(currentDist - lastDistance);
        if (lastDistance > 0 && delta >= DIST_THRESHOLD && zJolt < vibration_limit) {
          triggerPothole();
          // UPDATE lastDistance immediately to prevent double trigger
          lastDistance = currentDist; 
        }
        lastDistance = currentDist;
      }
    }
  }
}

void triggerPothole() {
  Serial.println(">>> POTHOLE DETECTED!");
  digitalWrite(BUZZER_PIN, HIGH);
  
  if (deviceConnected) {
    uint8_t signal = 1;
    pCharacteristic->setValue(&signal, 1);
    pCharacteristic->notify();
  }
  
  delay(300);
  digitalWrite(BUZZER_PIN, LOW);
  delay(1000); 

  // --- THE CRITICAL FIX: FLUSH BUFFER ---
  // This clears all the old "pothole data" that was sent while we were beeping
  while(LiDAR.available()) {
    LiDAR.read();
  }
  Serial.println(">>> Buffer Cleared. Ready for next hole.");
}