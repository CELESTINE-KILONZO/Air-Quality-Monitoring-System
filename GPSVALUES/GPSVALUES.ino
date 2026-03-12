#include <TinyGPSPlus.h>
#include <HardwareSerial.h>

// GPS Configuration
#define GPS_RX 16  // GPS TX connects here
#define GPS_TX 17  // GPS RX connects here

HardwareSerial gpsSerial(1);  // Use Serial1
TinyGPSPlus gps;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  
  Serial.println("\n================================");
  Serial.println("    GPS MODULE TEST");
  Serial.println("================================\n");
  Serial.println("Initializing GPS...");
  Serial.println("Waiting for satellite lock...");
  Serial.println("(This may take 30-60 seconds)\n");
}

void loop() {
  // Read GPS data
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }
  
  // Display GPS info every 2 seconds
  static unsigned long lastDisplay = 0;
  if (millis() - lastDisplay >= 2000) {
    displayGPSInfo();
    lastDisplay = millis();
  }
}

void displayGPSInfo() {
  Serial.println("========================================");
  
  // Check if GPS has valid location
  if (gps.location.isValid()) {
    Serial.println("✓ GPS LOCKED!");
    Serial.println("");
    
    // Latitude
    Serial.print("Latitude:  ");
    Serial.println(gps.location.lat(), 6);
    
    // Longitude
    Serial.print("Longitude: ");
    Serial.println(gps.location.lng(), 6);
    
    // Altitude
    if (gps.altitude.isValid()) {
      Serial.print("Altitude:  ");
      Serial.print(gps.altitude.meters());
      Serial.println(" meters");
    }
    
    // Speed
    if (gps.speed.isValid()) {
      Serial.print("Speed:     ");
      Serial.print(gps.speed.kmph());
      Serial.println(" km/h");
    }
    
    // Satellites
    if (gps.satellites.isValid()) {
      Serial.print("Satellites: ");
      Serial.println(gps.satellites.value());
    }
    
    // Date & Time
    if (gps.date.isValid() && gps.time.isValid()) {
      Serial.print("Date/Time: ");
      Serial.print(gps.date.day());
      Serial.print("/");
      Serial.print(gps.date.month());
      Serial.print("/");
      Serial.print(gps.date.year());
      Serial.print(" ");
      Serial.print(gps.time.hour());
      Serial.print(":");
      Serial.print(gps.time.minute());
      Serial.print(":");
      Serial.println(gps.time.second());
    }
    
  } else {
    Serial.println("⏳ Searching for satellites...");
    
    // Show number of satellites being tracked
    if (gps.satellites.isValid()) {
      Serial.print("Satellites visible: ");
      Serial.println(gps.satellites.value());
    }
    
    // Check if GPS is communicating
    if (gps.charsProcessed() < 10) {
      Serial.println("⚠️ No GPS data received!");
      Serial.println("Check wiring:");
      Serial.println("  GPS TX → ESP32 GPIO 16");
      Serial.println("  GPS RX → ESP32 GPIO 17");
      Serial.println("  VCC → 3.3V");
      Serial.println("  GND → GND");
    }
  }
  
  Serial.println("========================================\n");
}
