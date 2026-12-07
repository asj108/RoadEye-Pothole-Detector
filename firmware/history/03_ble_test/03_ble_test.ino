#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

BLECharacteristic *pCharacteristic;
bool deviceConnected = false;
unsigned long lastSendTime = 0;

#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) { 
      deviceConnected = true; 
      Serial.println(">>> ESP32: Connection Recognized!");
    };
    void onDisconnect(BLEServer* pServer) { 
      deviceConnected = false;
      Serial.println(">>> ESP32: Disconnected. Restarting Advertising...");
      BLEDevice::startAdvertising(); 
    }
};

void setup() {
  Serial.begin(115200);
  BLEDevice::init("TEST");
  
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_WRITE  |
                      BLECharacteristic::PROPERTY_NOTIFY |
                      BLECharacteristic::PROPERTY_INDICATE
                    );
  
  pCharacteristic->addDescriptor(new BLE2902());

  pService->start();
  
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  // Help with iPhone/Android sync
  pAdvertising->setMinPreferred(0x12);
  
  BLEDevice::startAdvertising();
  Serial.println("Ready! Waiting for App...");
}

void loop() {
  if (deviceConnected) {
    if (millis() - lastSendTime > 5000) {
      uint8_t value = 1;
      pCharacteristic->setValue(&value, 1);
      pCharacteristic->notify();
      Serial.println(">>> Sent '1' to Phone");
      lastSendTime = millis();
    }
  } else {
    // Optional: Slow down the "Disconnected" print so it doesn't flood your monitor
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 2000) {
      Serial.println("Waiting for connection...");
      lastPrint = millis();
    }
  }
}