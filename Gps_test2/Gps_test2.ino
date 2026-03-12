/*
   ESP32 GPS + Firebase Realtime Database
   Stores GPS history with timestamp
*/

#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <time.h>

// -------------------- WIFI --------------------
#define WIFI_SSID "Codegal"
#define WIFI_PASSWORD "Cele2003@"

// -------------------- FIREBASE --------------------
#define API_KEY "AIzaSyAY3ptXUyPbOLc_g8FXfuvEhZGeXfYF4Qg"
#define DATABASE_URL "https://iot-gps-tracker-c15e2-default-rtdb.europe-west1.firebasedatabase.app"

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// -------------------- GPS --------------------
#define GPS_RX 2
#define GPS_TX 4
HardwareSerial gpsSerial(2);
static const uint32_t GPSBaud = 9600;
TinyGPSPlus gps;

// -------------------- TIME (for timestamp) --------------------
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 10800;      // Kenya GMT+3
const int daylightOffset_sec = 0;

void setup() {
  Serial.begin(115200);

  // Initialize GPS
  gpsSerial.begin(GPSBaud, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.println("GPS Initialized!");

  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nConnected to WiFi");

  // Configure time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Configure Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Firebase Ready!");
}

void loop() {

  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  if (gps.location.isUpdated()) {

    float latitude = gps.location.lat();
    float longitude = gps.location.lng();
    float speed = gps.speed.kmph();
    int satellites = gps.satellites.value();

    Serial.println("Sending to Firebase...");
    Serial.print("Lat: "); Serial.println(latitude, 6);
    Serial.print("Lng: "); Serial.println(longitude, 6);

    // Get current time
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
      Serial.println("Failed to obtain time");
      return;
    }

    char timeString[30];
    strftime(timeString, sizeof(timeString), "%Y-%m-%d_%H-%M-%S", &timeinfo);

    String path = "/GPS_HISTORY/" + String(timeString);

    FirebaseJson json;
    json.set("latitude", latitude);
    json.set("longitude", longitude);
    json.set("speed_kmph", speed); 
    json.set("satellites", satellites);

    if (Firebase.RTDB.setJSON(&fbdo, path, &json)) {
      Serial.println("Data sent successfully!");
    } else {
      Serial.println("Firebase Error: " + fbdo.errorReason());
    }

    Serial.println("-----------------------------------");
    delay(5000);  // Send every 5 seconds
  }

  if (millis() > 10000 && gps.charsProcessed() < 10) {
    Serial.println("No GPS data received: check wiring");
    delay(5000);
  }
}
