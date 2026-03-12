#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

// --- NEW LIBRARY MODULAR INCLUDES ---
#include <FirebaseClient.h>
// These sub-headers are REQUIRED for the types you're using
#include <core/Registration.h> 
#include <service/RTDB.h>
#include <FirebaseJson.h> 

#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <time.h>

// -------------------- WIFI --------------------
#define WIFI_SSID "Codegal"
#define WIFI_PASSWORD "Cele2003@"

// -------------------- FIREBASE --------------------
#define API_KEY "AIzaSyAY3ptXUyPbOLc_g8FXfuvEhZGeXfYF4Qg"
#define DATABASE_URL "https://iot-gps-tracker-c15e2-default-rtdb.europe-west1.firebasedatabase.app"

// -------------------- GPS --------------------
#define GPS_RX 16 // Moved to 16 to avoid Pin 2 LED conflict
#define GPS_TX 17
HardwareSerial gpsSerial(2);
TinyGPSPlus gps;

// Firebase Objects
WiFiClientSecure ssl;
DefaultNetwork network;
AsyncClientClass aClient(ssl, getNetwork(network));
FirebaseApp app;
RealtimeDatabase Database;
AsyncResult result;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  configTime(10800, 0, "pool.ntp.org"); // Kenya GMT+3

  ssl.setInsecure(); 
  
  // Initialize Firebase
  initializeApp(aClient, app, getAuth(new UserAuth(API_KEY))); 
  app.getApp<RealtimeDatabase>(Database);
  Database.url(DATABASE_URL);

  Serial.println("System Ready!");
}

void loop() {
  app.loop();
  Database.loop();

  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  if (gps.location.isUpdated()) {
    uploadGpsData();
  }
  
  // Debug: If no data after 10s
  if (millis() > 10000 && gps.charsProcessed() < 10) {
    static unsigned long lastErr = 0;
    if (millis() - lastErr > 5000) {
      Serial.println("Error: Check GPS wiring (TX/RX)!");
      lastErr = millis();
    }
  }
}

void uploadGpsData() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  char timeStr[30];
  strftime(timeStr, sizeof(timeStr), "%Y-%m-%d_%H-%M-%S", &timeinfo);
  String path = "/GPS_HISTORY/" + String(timeStr);

  // Using FirebaseJson for easier data handling
  FirebaseJson json;
  json.add("latitude", gps.location.lat());
  json.add("longitude", gps.location.lng());
  json.add("satellites", (int)gps.satellites.value());

  Serial.println("Uploading...");
  Database.set<FirebaseJson>(aClient, path, json, result);
}
