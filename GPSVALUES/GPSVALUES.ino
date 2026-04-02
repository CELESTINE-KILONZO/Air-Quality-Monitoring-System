#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <WebServer.h>

// ==================== WiFi CONFIG ====================
const char* ssid = "Redmi Note 14 Pro";
const char* password = "cele1234";

// ==================== GPS CONFIG ====================
#define GPS_RX 16
#define GPS_TX 17
HardwareSerial gpsSerial(1);
TinyGPSPlus gps;

// ==================== WEB SERVER ====================
WebServer server(80);

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  
  Serial.println("\n================================");
  Serial.println("   GPS TRACKER WITH DASHBOARD");
  Serial.println("================================\n");
  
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
    Serial.println("✓ Open browser: http://" + WiFi.localIP().toString());
  } else {
    Serial.println("\n✗ WiFi Failed!");
  }
  
  // Setup web routes
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
  
  Serial.println("\n✓ GPS Initialized");
  Serial.println("✓ System Ready!\n");
}

void loop() {
  server.handleClient();
  
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }
  
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 2000) {
    displayGPSInfo();
    lastPrint = millis();
  }
}

// ==================== GPS DISPLAY ====================
void displayGPSInfo() {
  Serial.println("========================================");
  
  if (gps.location.isValid()) {
    Serial.println("✓ GPS LOCKED!");
    Serial.print("Latitude:  "); Serial.println(gps.location.lat(), 6);
    Serial.print("Longitude: "); Serial.println(gps.location.lng(), 6);
    Serial.print("Altitude:  "); Serial.print(gps.altitude.meters()); Serial.println(" m");
    Serial.print("Speed:     "); Serial.print(gps.speed.kmph()); Serial.println(" km/h");
    Serial.print("Satellites: "); Serial.println(gps.satellites.value());
  } else {
    Serial.println("⏳ Searching...");
    if (gps.satellites.isValid()) {
      Serial.print("Satellites: "); Serial.println(gps.satellites.value());
    }
  }
  
  Serial.println("========================================\n");
}

// ==================== WEB SERVER HANDLERS ====================
void handleData() {
  String json = "{";
  
  if (gps.location.isValid()) {
    json += "\"locked\":true,";
    json += "\"lat\":" + String(gps.location.lat(), 6) + ",";
    json += "\"lon\":" + String(gps.location.lng(), 6) + ",";
    json += "\"altitude\":" + String(gps.altitude.meters(), 2) + ",";
    json += "\"speed\":" + String(gps.speed.kmph(), 2) + ",";
    json += "\"satellites\":" + String(gps.satellites.value()) + ",";
    json += "\"heading\":" + String(gps.course.deg(), 1) + ",";
    
    json += "\"date\":\"" + String(gps.date.day()) + "/" + 
            String(gps.date.month()) + "/" + String(gps.date.year()) + "\",";
    
    String timeStr = "";
    if (gps.time.hour() < 10) timeStr += "0";
    timeStr += String(gps.time.hour()) + ":";
    if (gps.time.minute() < 10) timeStr += "0";
    timeStr += String(gps.time.minute()) + ":";
    if (gps.time.second() < 10) timeStr += "0";
    timeStr += String(gps.time.second());
    json += "\"time\":\"" + timeStr + "\"";
    
  } else {
    json += "\"locked\":false,";
    json += "\"satellites\":" + String(gps.satellites.value());
  }
  
  json += "}";
  server.send(200, "application/json", json);
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><title>GPS Tracker</title>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<link rel='stylesheet' href='https://unpkg.com/leaflet@1.9.4/dist/leaflet.css'/>";
  html += "<script src='https://unpkg.com/leaflet@1.9.4/dist/leaflet.js'></script>";
  html += "<style>";
  html += "*{margin:0;padding:0;box-sizing:border-box}";
  html += "body{font-family:'Segoe UI',Arial,sans-serif;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);padding:20px;min-height:100vh}";
  html += ".container{max-width:1200px;margin:0 auto}";
  html += ".header{background:white;border-radius:15px;padding:30px;margin-bottom:20px;box-shadow:0 10px 30px rgba(0,0,0,0.3);text-align:center}";
  html += "h1{color:#333;margin-bottom:10px}";
  html += ".subtitle{color:#666;font-size:14px}";
  html += ".status-badge{display:inline-block;padding:8px 20px;border-radius:20px;margin-top:15px;font-weight:bold}";
  html += ".status-locked{background:#4CAF50;color:white}";
  html += ".status-searching{background:#FF9800;color:white}";
  html += "#map{height:400px;border-radius:15px;box-shadow:0 10px 30px rgba(0,0,0,0.3);margin-bottom:20px}";
  html += ".stats-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:20px;margin-bottom:20px}";
  html += ".stat-card{background:white;border-radius:15px;padding:25px;box-shadow:0 10px 30px rgba(0,0,0,0.3)}";
  html += ".stat-label{color:#666;font-size:14px;margin-bottom:8px}";
  html += ".stat-value{color:#333;font-size:28px;font-weight:bold}";
  html += ".stat-unit{color:#999;font-size:16px;font-weight:normal}";
  html += ".stat-icon{font-size:40px;margin-bottom:10px}";
  html += ".info-card{background:white;border-radius:15px;padding:25px;box-shadow:0 10px 30px rgba(0,0,0,0.3)}";
  html += ".info-row{display:flex;justify-content:space-between;padding:12px 0;border-bottom:1px solid #eee}";
  html += ".info-row:last-child{border-bottom:none}";
  html += ".info-label{color:#666;font-weight:500}";
  html += ".info-value{color:#333;font-weight:bold}";
  html += ".map-link{display:inline-block;background:#4285F4;color:white;padding:12px 24px;border-radius:8px;text-decoration:none;margin-top:15px}";
  html += ".timestamp{text-align:center;color:white;margin-top:20px;font-size:12px;opacity:0.8}";
  html += ".pulse{width:20px;height:20px;background:#4CAF50;border-radius:50%;display:inline-block;margin-right:10px;animation:pulse 2s infinite}";
  html += "@keyframes pulse{0%,100%{opacity:1;transform:scale(1)}50%{opacity:0.5;transform:scale(0.95)}}";
  html += "</style></head><body>";
  html += "<div class='container'>";
  html += "<div class='header'><h1>🛰️ GPS Location Tracker</h1>";
  html += "<p class='subtitle'>Real-time GPS Monitoring System</p>";
  html += "<div id='statusBadge' class='status-badge status-searching'><span class='pulse'></span>Searching for GPS...</div></div>";
  html += "<div id='map'></div>";
  html += "<div class='stats-grid'>";
  html += "<div class='stat-card'><div class='stat-icon'>📍</div><div class='stat-label'>Latitude</div><div class='stat-value' id='latitude'>--</div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>🌍</div><div class='stat-label'>Longitude</div><div class='stat-value' id='longitude'>--</div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>⛰️</div><div class='stat-label'>Altitude</div><div class='stat-value'><span id='altitude'>--</span><span class='stat-unit'>m</span></div></div>";
  html += "<div class='stat-card'><div class='stat-icon'>🚗</div><div class='stat-label'>Speed</div><div class='stat-value'><span id='speed'>--</span><span class='stat-unit'>km/h</span></div></div>";
  html += "</div>";
  html += "<div class='info-card'>";
  html += "<div class='info-row'><span class='info-label'>🛰️ Satellites</span><span class='info-value' id='satellites'>--</span></div>";
  html += "<div class='info-row'><span class='info-label'>🕐 Date</span><span class='info-value' id='date'>--</span></div>";
  html += "<div class='info-row'><span class='info-label'>⏰ Time (UTC)</span><span class='info-value' id='time'>--</span></div>";
  html += "<div class='info-row'><span class='info-label'>🧭 Heading</span><span class='info-value' id='heading'>--</span></div>";
  html += "<div style='text-align:center'><a href='#' id='googleMapsLink' class='map-link' target='_blank'>📱 Open in Google Maps</a></div>";
  html += "</div>";
  html += "<div class='timestamp'>Last updated: <span id='timestamp'>--</span></div>";
  html += "</div>";
  html += "<script>";
  html += "var map=L.map('map').setView([0.134286,37.709158],15);";
  html += "L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',{attribution:'© OpenStreetMap contributors'}).addTo(map);";
  html += "var marker=null,circle=null;";
  html += "function updateData(){";
  html += "fetch('/data').then(r=>r.json()).then(data=>{";
  html += "if(data.locked){";
  html += "document.getElementById('statusBadge').className='status-badge status-locked';";
  html += "document.getElementById('statusBadge').innerHTML='<span class=\"pulse\"></span> GPS Locked';";
  html += "document.getElementById('latitude').textContent=data.lat.toFixed(6);";
  html += "document.getElementById('longitude').textContent=data.lon.toFixed(6);";
  html += "document.getElementById('altitude').textContent=data.altitude.toFixed(1);";
  html += "document.getElementById('speed').textContent=data.speed.toFixed(1);";
  html += "document.getElementById('satellites').textContent=data.satellites;";
  html += "document.getElementById('date').textContent=data.date;";
  html += "document.getElementById('time').textContent=data.time;";
  html += "document.getElementById('heading').textContent=data.heading+'°';";
  html += "var mapsUrl='https://www.google.com/maps?q='+data.lat+','+data.lon;";
  html += "document.getElementById('googleMapsLink').href=mapsUrl;";
  html += "var latLng=[data.lat,data.lon];";
  html += "if(marker){marker.setLatLng(latLng);circle.setLatLng(latLng);}else{";
  html += "marker=L.marker(latLng).addTo(map).bindPopup('<b>Current Location</b><br>Lat: '+data.lat.toFixed(6)+'<br>Lon: '+data.lon.toFixed(6));";
  html += "circle=L.circle(latLng,{color:'#4CAF50',fillColor:'#4CAF50',fillOpacity:0.2,radius:50}).addTo(map);}";
  html += "map.setView(latLng);}else{";
  html += "document.getElementById('statusBadge').className='status-badge status-searching';";
  html += "document.getElementById('statusBadge').innerHTML='<span class=\"pulse\"></span> Searching...';";
  html += "document.getElementById('satellites').textContent=data.satellites||0;}";
  html += "document.getElementById('timestamp').textContent=new Date().toLocaleString();";
  html += "}).catch(err=>console.error('Error:',err));}";
  html += "updateData();setInterval(updateData,2000);";
  html += "</script></body></html>";
  
  server.send(200, "text/html", html);
}
