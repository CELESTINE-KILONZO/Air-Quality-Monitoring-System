

#include <TinyGPS++.h>
#include <SoftwareSerial.h>
#define GPS_RX_PIN 4  // Connect to GPS TX
#define GPS_TX_PIN 3  // Connect to GPS RX

// Create GPS object
TinyGPSPlus gps;

// Create software serial for GPS
SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);

void setup() {
  // Initialize serial communication with computer
  Serial.begin(9600);
  
  // Initialize GPS serial communication
  gpsSerial.begin(9600);
  
  Serial.println("GPS Module Test");
  Serial.println("Waiting for GPS signal...");
  Serial.println("----------------------------");
}

void loop() {
  // Read data from GPS module
  while (gpsSerial.available() > 0) {
    if (gps.encode(gpsSerial.read())) {
      displayGPSInfo();
    }
  }
  
  // If no data received in 5 seconds, show warning
  if (millis() > 5000 && gps.charsProcessed() < 10) {
    Serial.println("No GPS data received. Check wiring!");
    delay(1000);
  }
}

void displayGPSInfo() {
  // Display location
  if (gps.location.isValid()) {
    Serial.print("Latitude: ");
    Serial.println(gps.location.lat(), 6);
    
    Serial.print("Longitude: ");
    Serial.println(gps.location.lng(), 6);
    
    Serial.print("Altitude: ");
    Serial.print(gps.altitude.meters());
    Serial.println(" meters");
  } else {
    Serial.println("Location: INVALID");
  }
  
  // Display date and time
  if (gps.date.isValid() && gps.time.isValid()) {
    Serial.print("Date: ");
    Serial.print(gps.date.day());
    Serial.print("/");
    Serial.print(gps.date.month());
    Serial.print("/");
    Serial.println(gps.date.year());
    
    Serial.print("Time: ");
    if (gps.time.hour() < 10) Serial.print("0");
    Serial.print(gps.time.hour());
    Serial.print(":");
    if (gps.time.minute() < 10) Serial.print("0");
    Serial.print(gps.time.minute());
    Serial.print(":");
    if (gps.time.second() < 10) Serial.print("0");
    Serial.println(gps.time.second());
  }
  
  // Display speed
  if (gps.speed.isValid()) {
    Serial.print("Speed: ");
    Serial.print(gps.speed.kmph());
    Serial.println(" km/h");
  }
  
  // Display number of satellites
  if (gps.satellites.isValid()) {
    Serial.print("Satellites: ");
    Serial.println(gps.satellites.value());
  }
  
  Serial.println("----------------------------");
  delay(2000);  // Update every 2 seconds
}
