
/*
   ESP32 GPS Code - Fixed for Hardware Serial
   Based on TinyGPS++ example
*/

#include <TinyGPSPlus.h>
#include <HardwareSerial.h>

// GPS Serial on Serial2 (Hardware UART)
#define GPS_RX 2
#define GPS_TX 4
HardwareSerial gpsSerial(2);  // Use Serial2

static const uint32_t GPSBaud = 9600;

// The TinyGPS++ object
TinyGPSPlus gps;

void setup() {
  Serial.begin(9600);  // Debug serial (higher baud for ESP32)
  
  // Initialize GPS on Serial2 with custom pins
  gpsSerial.begin(GPSBaud, SERIAL_8N1, GPS_RX, GPS_TX);
  
  Serial.println("GPS Initialized!");
  Serial.println("Waiting for GPS signal...");
}

void loop() {
  // Read GPS data
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
    
    if (gps.location.isUpdated()) {
      // Latitude in degrees (double)
      Serial.print("Latitude= ");
      Serial.print(gps.location.lat(), 6);
      // Longitude in degrees (double)
      Serial.print(" Longitude= ");
      Serial.println(gps.location.lng(), 6);

      // Altitude in meters (double)
      Serial.print("Altitude in meters = ");
      Serial.println(gps.altitude.meters());

      // Number of satellites in use (u32)
      Serial.print("Satellites = ");
      Serial.println(gps.satellites.value());

      // Speed in km/h (double)
      Serial.print("Speed in km/h = ");
      Serial.println(gps.speed.kmph());

      Serial.println("-----------------------------------");
    }
  }
  
  // Check if GPS has valid data
  if (millis() > 5000 && gps.charsProcessed() < 10) {
    Serial.println("No GPS data received: check wiring");
    delay(5000);
  }
}
