#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

// ==================== WiFi CONFIG ====================
const char* ssid = "Codegal";
const char* password = "Cele2003@";

// ==================== GPS CONFIG ====================
#define GPS_RX 16
#define GPS_TX 17
HardwareSerial gpsSerial(1);
TinyGPSPlus gps;

// ==================== GSM CONFIG ====================
#define GSM_RX 4
#define GSM_TX 5
HardwareSerial gsm(2);

// ==================== MQ135 ====================
#define MQ135_PIN 34
int gasValue = 0;
int gasThreshold = 700;

// ==================== PHONE NUMBER ====================
String number1 = "+254794713667";

// ==================== TIMING ====================
unsigned long smsWaitTime = 15000;
unsigned long smsSentTime;
bool alertTriggered = false;
bool replyReceived = false;

// ==================== LOCATION DATA ====================
String currentAddress = "Fetching address...";
unsigned long lastAddressUpdate = 0;

// ==================== WEB SERVER ====================
WebServer server(80);

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  gsm.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
  
  Serial.println("\n========================================");
  Serial.println("  GPS + GAS MONITORING SYSTEM");
  Serial.println("========================================\n");
  
  // Initialize GSM
  Serial.println("Initializing GSM...");
  initGSM();
  
  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ WiFi Connected!");
    Serial.print("✓ IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.println("✓ Dashboard: http://" + WiFi.localIP().toString());
  } else {
    Serial.println("\n✗ WiFi Failed - Dashboard unavailable");
  }
  
  // Setup web routes
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/address", handleAddress);
  server.begin();
  
  Serial.println("\n✓ System Ready!");
  Serial.println("========================================\n");
}

// ==================== MAIN LOOP ====================
void loop() {
  // Handle web requests
  server.handleClient();
  
  // Read GPS data
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }
  
  // Update address every 30 seconds if GPS locked
  if (gps.location.isValid() && (millis() - lastAddressUpdate > 30000)) {
    updateAddress();
    lastAddressUpdate = millis();
  }
  
  // Read gas sensor
  gasValue = analogRead(MQ135_PIN);
  
  // Print status every 2 seconds
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 2000) {
    displayStatus();
    lastPrint = millis();
  }
  
  // Check for gas threshold
  if (gasValue >= gasThreshold && !alertTriggered) {
    Serial.println("\n🚨 GAS ALERT TRIGGERED!");
    sendAlertSMS();
    smsSentTime = millis();
    alertTriggered = true;
    replyReceived = false;
  }
  
  // Monitor alert state
  if (alertTriggered && !replyReceived) {
    checkSMSReply();
    
    if (millis() - smsSentTime >= smsWaitTime) {
      Serial.println("⏰ No reply - Making call...");
      makeCall();
      alertTriggered = false;
      delay(30000); // 30s cooldown
    }
  }
}

// ==================== ADDRESS LOOKUP ====================
void updateAddress() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  HTTPClient http;
  String url = "http://nominatim.openstreetmap.org/reverse?format=json&lat=";
  url += String(gps.location.lat(), 6);
  url += "&lon=" + String(gps.location.lng(), 6);
  url += "&zoom=18&addressdetails=1";
  
  http.begin(url);
  http.addHeader("User-Agent", "ESP32-GPS-Tracker");
  
  int httpCode = http.GET();
  
  if (httpCode == 200) {
    String payload = http.getString();
    
    // Simple JSON parsing for address
    int displayIndex = payload.indexOf("\"display_name\":\"");
    if (displayIndex > 0) {
      int start = displayIndex + 16;
      int end = payload.indexOf("\"", start);
      currentAddress = payload.substring(start, end);
      
      // Limit to first 100 characters for SMS
      if (currentAddress.length() > 100) {
        currentAddress = currentAddress.substring(0, 97) + "...";
      }
      
      Serial.println("📍 Address updated: " + currentAddress);
    }
  }
  
  http.end();
}

// ==================== DISPLAY STATUS ====================
void displayStatus() {
  Serial.println("========================================");
  Serial.print("💨 Gas: "); Serial.print(gasValue); Serial.println(" PPM");
  
  if (gps.location.isValid()) {
    Serial.println("📍 GPS: LOCKED");
    Serial.print("   Lat: "); Serial.println(gps.location.lat(), 6);
    Serial.print("   Lon: "); Serial.println(gps.location.lng(), 6);
    Serial.print("   Sats: "); Serial.println(gps.satellites.value());
    Serial.print("   Location: "); Serial.println(currentAddress);
  } else {
    Serial.print("📍 GPS: Searching (");
    if (gps.satellites.isValid()) {
      Serial.print(gps.satellites.value());
      Serial.println(" sats)");
    } else {
      Serial.println("0 sats)");
    }
  }
  Serial.println("========================================\n");
}

// ==================== GSM FUNCTIONS ====================
void initGSM() {
  gsm.println("AT");
  delay(1000);
  gsm.println("AT+CMGF=1");
  delay(1000);
  gsm.println("AT+CNMI=2,2,0,0,0");
  delay(1000);
  Serial.println("✓ GSM Ready");
}

void sendAlertSMS() {
  Serial.println("📱 Sending SMS with location...");
  
  String msg = "GAS ALERT!\nLevel: " + String(gasValue) + " PPM\n";
  
  if (gps.location.isValid()) {
    // Update address one more time for SMS
    if (WiFi.status() == WL_CONNECTED) {
      updateAddress();
    }
    
    msg += "\nLocation:\n" + currentAddress + "\n";
    msg += "\nCoordinates:\n";
    msg += String(gps.location.lat(), 6) + ", ";
    msg += String(gps.location.lng(), 6) + "\n";
    msg += "\nMap:\nhttps://maps.google.com/?q=";
    msg += String(gps.location.lat(), 6) + ",";
    msg += String(gps.location.lng(), 6);
  } else {
    msg += "\nGPS: Not locked";
  }
  
  msg += "\n\nReply STOP to cancel call.";
  
  sendSMS(number1, msg);
}

void sendSMS(String number, String message) {
  gsm.print("AT+CMGS=\"");
  gsm.print(number);
  gsm.println("\"");
  delay(1000);
  gsm.print(message);
  delay(100);
  gsm.write(26);
  delay(3000);
  
  while(gsm.available()) gsm.read();
  Serial.println("✓ SMS sent!");
}

void checkSMSReply() {
  if (gsm.available()) {
    String response = gsm.readString();
    
    if (response.indexOf("+CMT:") != -1) {
      if (response.indexOf("STOP") != -1 || response.indexOf("stop") != -1) {
        Serial.println("✓ User cancelled alert");
        replyReceived = true;
        alertTriggered = false;
      }
    }
  }
}

void makeCall() {
  Serial.println("📞 Calling...");
  gsm.println("ATD" + number1 + ";");
  delay(15000);
  gsm.println("ATH");
  delay(1000);
  Serial.println("✓ Call ended");
}

// ==================== WEB SERVER ====================
void handleAddress() {
  String json = "{\"address\":\"" + currentAddress + "\"}";
  server.send(200, "application/json", json);
}

void handleData() {
  String json = "{";
  json += "\"gas\":" + String(gasValue) + ",";
  json += "\"threshold\":" + String(gasThreshold) + ",";
  json += "\"alertActive\":" + String(alertTriggered ? "true" : "false") + ",";
  
  if (gps.location.isValid()) {
    json += "\"gpsLocked\":true,";
    json += "\"lat\":" + String(gps.location.lat(), 6) + ",";
    json += "\"lon\":" + String(gps.location.lng(), 6) + ",";
    json += "\"altitude\":" + String(gps.altitude.meters(), 1) + ",";
    json += "\"speed\":" + String(gps.speed.kmph(), 1) + ",";
    json += "\"satellites\":" + String(gps.satellites.value());
  } else {
    json += "\"gpsLocked\":false,";
    json += "\"satellites\":" + String(gps.satellites.isValid() ? gps.satellites.value() : 0);
  }
  
  json += "}";
  server.send(200, "application/json", json);
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><title>GPS + Gas Monitor</title>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<link rel='stylesheet' href='https://unpkg.com/leaflet@1.9.4/dist/leaflet.css'/>";
  html += "<script src='https://unpkg.com/leaflet@1.9.4/dist/leaflet.js'></script>";
  html += "<style>";
  html += "*{margin:0;padding:0;box-sizing:border-box}";
  html += "body{font-family:'Segoe UI',Arial,sans-serif;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);padding:20px;min-height:100vh}";
  html += ".container{max-width:1200px;margin:0 auto}";
  html += ".header{background:white;border-radius:15px;padding:20px;margin-bottom:20px;box-shadow:0 10px 30px rgba(0,0,0,0.3);text-align:center}";
  html += "h1{color:#333;font-size:24px;margin-bottom:5px}";
  html += ".subtitle{color:#666;font-size:13px}";
  html += ".status-badges{display:flex;justify-content:center;gap:10px;margin-top:15px;flex-wrap:wrap}";
  html += ".badge{padding:6px 15px;border-radius:20px;font-size:13px;font-weight:bold}";
  html += ".badge-success{background:#4CAF50;color:white}";
  html += ".badge-warning{background:#FF9800;color:white}";
  html += ".badge-danger{background:#f44336;color:white}";
  html += ".address-card{background:white;border-radius:12px;padding:15px;margin-bottom:15px;box-shadow:0 10px 30px rgba(0,0,0,0.3)}";
  html += ".address-label{color:#666;font-size:12px;margin-bottom:5px;font-weight:500}";
  html += ".address-value{color:#333;font-size:14px;line-height:1.5}";
  html += "#map{height:350px;border-radius:15px;box-shadow:0 10px 30px rgba(0,0,0,0.3);margin-bottom:20px}";
  html += ".stats-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:15px;margin-bottom:20px}";
  html += ".stat-card{background:white;border-radius:12px;padding:20px;box-shadow:0 10px 30px rgba(0,0,0,0.3);text-align:center}";
  html += ".stat-icon{font-size:30px;margin-bottom:8px}";
  html += ".stat-label{color:#666;font-size:12px;margin-bottom:5px}";
  html += ".stat-value{color:#333;font-size:24px;font-weight:bold}";
  html += ".stat-unit{color:#999;font-size:14px;font-weight:normal}";
  html += ".alert-banner{background:#f44336;color:white;padding:12px;border-radius:8px;text-align:center;margin-bottom:15px;display:none;animation:shake 0.5s}";
  html += "@keyframes shake{0%,100%{transform:translateX(0)}25%{transform:translateX(-5px)}75%{transform:translateX(5px)}}";
  html += ".map-links{display:flex;gap:10px;justify-content:center;margin-top:15px;flex-wrap:wrap}";
  html += ".map-btn{display:inline-block;background:#4285F4;color:white;padding:10px 20px;border-radius:8px;text-decoration:none;font-size:13px}";
  html += ".map-btn:hover{background:#357ae8}";
  html += ".satellite-btn{background:#34A853}";
  html += ".satellite-btn:hover{background:#2d8e47}";
  html += ".pulse{width:15px;height:15px;background:#4CAF50;border-radius:50%;display:inline-block;margin-right:8px;animation:pulse 2s infinite}";
  html += "@keyframes pulse{0%,100%{opacity:1;transform:scale(1)}50%{opacity:0.5;transform:scale(0.9)}}";
  html += ".timestamp{text-align:center;color:white;margin-top:15px;font-size:11px;opacity:0.8}";
  html += "</style></head><body>";
  html += "<div class='container'>";
  html += "<div class='header'>";
  html += "<h1>🛰️ GPS + Gas Monitoring System</h1>";
  html += "<p class='subtitle'>Real-time Air Quality & Location Tracking</p>";
  html += "<div class='status-badges'>";
  html += "<div id='gpsStatus' class='badge badge-warning'>GPS Searching...</div>";
  html += "<div id='gasStatus' class='badge badge-success'>Gas Normal</div>";
  html += "</div></div>";
  html += "<div id='alertBanner' class='alert-banner'>⚠️ DANGER! High gas levels detected!</div>";
  html += "<div class='address-card'>";
  html += "<div class='address-label'>📍 Current Location</div>";
  html += "<div class='address-value' id='address'>Fetching address...</div>";
  html += "</div>";
  html += "<div id='map'></div>";
  html += "<div class='stats-grid'>";
  html += "<div class='stat-card'><div class='stat-icon'>💨</div><div class='stat-label'>Gas Level</div><div class='stat-value'><span id='gas'>--</span><span class='stat-unit'>PPM</span></div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>📍</div><div class='stat-label'>Latitude</div><div class='stat-value' id='lat' style='font-size:18px'>--</div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>🌍</div><div class='stat-label'>Longitude</div><div class='stat-value' id='lon' style='font-size:18px'>--</div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>⛰️</div><div class='stat-label'>Altitude</div><div class='stat-value'><span id='alt'>--</span><span class='stat-unit'>m</span></div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>🚗</div><div class='stat-label'>Speed</div><div class='stat-value'><span id='spd'>--</span><span class='stat-unit'>km/h</span></div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>🛰️</div><div class='stat-label'>Satellites</div><div class='stat-value' id='sats'>--</div></div>";
  html += "</div>";
  html += "<div style='background:white;border-radius:12px;padding:20px;box-shadow:0 10px 30px rgba(0,0,0,0.3)'>";
  html += "<div class='map-links'>";
  html += "<a href='#' id='mapLink' class='map-btn' target='_blank'>📍 Open in Google Maps</a>";
  html += "<a href='#' id='satLink' class='map-btn satellite-btn' target='_blank'>🛰️ Satellite View</a>";
  html += "</div></div>";
  html += "<div class='timestamp'>Last updated: <span id='time'>--</span></div>";
  html += "</div>";
  html += "<script>";
  html += "var map=L.map('map').setView([0.134286,37.709158],18);";
  html += "L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',{attribution:'© OpenStreetMap',maxZoom:19}).addTo(map);";
  html += "var marker=null,circle=null;";
  html += "function updateData(){";
  html += "fetch('/data').then(r=>r.json()).then(d=>{";
  html += "document.getElementById('gas').textContent=d.gas;";
  html += "var gpsStatus=document.getElementById('gpsStatus');";
  html += "var gasStatus=document.getElementById('gasStatus');";
  html += "var alertBanner=document.getElementById('alertBanner');";
  html += "if(d.gas<100){gasStatus.textContent='Gas: Excellent';gasStatus.className='badge badge-success';alertBanner.style.display='none';}";
  html += "else if(d.gas<d.threshold){gasStatus.textContent='Gas: Moderate';gasStatus.className='badge badge-warning';alertBanner.style.display='none';}";
  html += "else{gasStatus.textContent='Gas: DANGER!';gasStatus.className='badge badge-danger';alertBanner.style.display='block';}";
  html += "if(d.gpsLocked){";
  html += "gpsStatus.innerHTML='<span class=\"pulse\"></span>GPS Locked';gpsStatus.className='badge badge-success';";
  html += "document.getElementById('lat').textContent=d.lat.toFixed(6);";
  html += "document.getElementById('lon').textContent=d.lon.toFixed(6);";
  html += "document.getElementById('alt').textContent=d.altitude.toFixed(1);";
  html += "document.getElementById('spd').textContent=d.speed.toFixed(1);";
  html += "document.getElementById('sats').textContent=d.satellites;";
  html += "fetch('/address').then(r=>r.json()).then(a=>{document.getElementById('address').textContent=a.address;});";
  html += "var mapUrl='https://www.google.com/maps?q='+d.lat+','+d.lon;";
  html += "var satUrl='https://www.google.com/maps/@'+d.lat+','+d.lon+',19z/data=!3m1!1e3';";
  html += "document.getElementById('mapLink').href=mapUrl;";
  html += "document.getElementById('satLink').href=satUrl;";
  html += "var pos=[d.lat,d.lon];";
  html += "var markerColor=d.gas>=d.threshold?'red':'green';";
  html += "if(marker){marker.setLatLng(pos);circle.setLatLng(pos);circle.setStyle({color:markerColor,fillColor:markerColor});}";
  html += "else{marker=L.marker(pos).addTo(map).bindPopup('<b>Current Location</b><br>Gas: '+d.gas+' PPM<br>Lat: '+d.lat.toFixed(6)+'<br>Lon: '+d.lon.toFixed(6));";
  html += "circle=L.circle(pos,{color:markerColor,fillColor:markerColor,fillOpacity:0.2,radius:30}).addTo(map);}";
  html += "map.setView(pos,18);}";
  html += "else{gpsStatus.innerHTML='GPS Searching...';gpsStatus.className='badge badge-warning';";
  html += "document.getElementById('sats').textContent=d.satellites||0;}";
  html += "document.getElementById('time').textContent=new Date().toLocaleString();";
  html += "}).catch(e=>console.error(e));}";
  html += "updateData();setInterval(updateData,2000);";
  html += "</script></body></html>";
  
  server.send(200, "text/html", html);
}
