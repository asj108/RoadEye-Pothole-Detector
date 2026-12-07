#include <HardwareSerial.h>

// PIN DEFINITIONS - Use 4 and 5 for boards with PSRAM
#define TF_RX 4         // Connect to TFmini Green (TX)
#define TF_TX 5         // Connect to TFmini White (RX)
#define BUZZER_PIN 8    
#define THRESHOLD 10    // cm change to trigger alert

HardwareSerial LiDAR(1);
int lastDistance = 0;

void setup() {
  Serial.begin(115200);
  
  // Initialize Serial1 on GPIO 4 (RX) and 5 (TX)
  LiDAR.begin(115200, SERIAL_8N1, TF_RX, TF_TX);
  
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.println("System Ready: Using GPIO 4/5 for PSRAM Safety.");
}

void loop() {
  if (LiDAR.available() >= 9) {
    if (LiDAR.read() == 0x59 && LiDAR.read() == 0x59) {
      
      int dist_L = LiDAR.read();
      int dist_H = LiDAR.read();
      int currentDist = dist_L + (dist_H << 8);

      // Clear the rest of the 9-byte packet
      for(int i=0; i<5; i++) LiDAR.read();

      // Only process if the reading is valid
      if (currentDist > 0 && currentDist < 1200) {
        int delta = abs(currentDist - lastDistance);

        // Print to Serial Plotter (Blue: Distance, Red: Trigger)
        Serial.print(currentDist);
        Serial.print(",");
        
        if (lastDistance > 0 && delta >= THRESHOLD) {
          Serial.println(150); // Sharp spike on plotter
          digitalWrite(BUZZER_PIN, HIGH);
          delay(80); 
          digitalWrite(BUZZER_PIN, LOW);
        } else {
          Serial.println(0);
        }

        lastDistance = currentDist;
      }
    }
  }
}