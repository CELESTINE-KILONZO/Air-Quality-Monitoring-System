#include <HardwareSerial.h>
#include <WiFi.h>
#include <WebServer.h>

// ==================== WiFi CONFIG ====================
const char* ssid = "Codegal";        // ← Change this
const char* password = "Cele2003"; // ← Change this

// ==================== GSM CONFIG ====================
#define GSM_RX 4
#define GSM_TX 5
HardwareSerial gsm(2); 

// ==================== MQ135 ====================
#define MQ135_PIN 34
int gasValue = 0;
int gasThreshold = 700;

// ==================== PHONE NUMBERS ====================
String number1 = "+254794713667";

// ==================== TIMING ====================
unsigned long smsWaitTime = 15000;
unsigned long smsSentTime;
bool alertTriggered = false;
bool replyReceived = false;

// ==================== WEB SERVER ====================
WebServer server(80);

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  gsm.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
  
  Serial.println("\n=================================");
  Serial.println("  AIR QUALITY MONITORING SYSTEM");
  Serial.println("=================================\n");
  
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
    Serial.println("✓ Open browser and go to: http://" + WiFi.localIP().toString());
  } else {
    Serial.println("\n✗ WiFi Connection Failed!");
    Serial.println("✗ Web dashboard will not work, but GSM alerts will continue");
  }
  
  // Setup web server routes
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();
  
  Serial.println("\n✓ System Ready!");
  Serial.println("=================================\n");
}

// ==================== MAIN LOOP ====================
void loop() {
  // Handle web requests
  server.handleClient();
  
  // Read gas sensor
  gasValue = analogRead(MQ135_PIN);
  Serial.print("MQ135 Gas Value: ");
  Serial.println(gasValue);

  // TRIGGER ALERT
  if (gasValue >= gasThreshold && !alertTriggered) {
    Serial.println("!!! THRESHOLD REACHED !!!");
    
    replyReceived = false; 
    sendAlertSMS(gasValue);
    smsSentTime = millis();
    alertTriggered = true;
  }

  // MONITOR ALERT STATE
  if (alertTriggered && !replyReceived) {
    checkSMSReply();
    
    if (millis() - smsSentTime >= smsWaitTime) {
      Serial.println("Timeout: No SMS reply. Initiating CALL...");
      makeCall();
      
      alertTriggered = false; 
      Serial.println("System Reset. Ready for next detection.");
      delay(30000); // 30-second cooldown
    }
  }

  delay(2000);
}

// ==================== WEB SERVER FUNCTIONS ====================

// Serve main HTML page
void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>Smart Air Quality Pollution System</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        body {
            font-family: Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            padding: 20px;
            min-height: 100vh;
        }
        .container {
            max-width: 800px;
            margin: 0 auto;
        }
        .card {
            background: white;
            border-radius: 15px;
            padding: 30px;
            margin-bottom: 20px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.3);
        }
        h1 {
            color: #333;
            text-align: center;
            margin-bottom: 10px;
        }
        .subtitle {
            text-align: center;
            color: #666;
            margin-bottom: 30px;
        }
        .gas-display {
            text-align: center;
            padding: 40px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            border-radius: 10px;
            color: white;
            margin-bottom: 20px;
        }
        .gas-value {
            font-size: 72px;
            font-weight: bold;
            margin: 20px 0;
        }
        .gas-label {
            font-size: 24px;
            opacity: 0.9;
        }
        .status-indicator {
            display: inline-block;
            width: 20px;
            height: 20px;
            border-radius: 50%;
            margin-right: 10px;
            animation: pulse 2s infinite;
        }
        .status-safe { background: #4CAF50; }
        .status-warning { background: #FF9800; }
        .status-danger { background: #f44336; }
        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.5; }
        }
        .info-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 15px;
            margin-top: 20px;
        }
        .info-item {
            background: #f5f5f5;
            padding: 15px;
            border-radius: 8px;
            text-align: center;
        }
        .info-label {
            color: #666;
            font-size: 14px;
            margin-bottom: 5px;
        }
        .info-value {
            color: #333;
            font-size: 24px;
            font-weight: bold;
        }
        .alert-banner {
            background: #f44336;
            color: white;
            padding: 15px;
            border-radius: 8px;
            text-align: center;
            margin-bottom: 20px;
            display: none;
            animation: shake 0.5s;
        }
        @keyframes shake {
            0%, 100% { transform: translateX(0); }
            25% { transform: translateX(-10px); }
            75% { transform: translateX(10px); }
        }
        .timestamp {
            text-align: center;
            color: #999;
            font-size: 12px;
            margin-top: 10px;
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="card">
            <h1>🌍 Air Quality Monitor</h1>
            <p class="subtitle">Real-time CO2 Gas Detection</p>
            
            <div id="alertBanner" class="alert-banner">
                ️ DANGER! Gas levels exceed safe threshold!
            </div>
            
            <div class="gas-display">
                <div class="gas-label">Current CO2 Level</div>
                <div class="gas-value" id="gasValue">---</div>
                <div class="gas-label">PPM</div>
            </div>
            
            <div class="info-grid">
                <div class="info-item">
                    <div class="info-label">Status</div>
                    <div class="info-value" id="status">
                        <span class="status-indicator status-safe"></span>
                        <span id="statusText">Loading...</span>
                    </div>
                </div>
                <div class="info-item">
                    <div class="info-label">Threshold</div>
                    <div class="info-value" id="threshold">700</div>
                </div>
                <div class="info-item">
                    <div class="info-label">Alert</div>
                    <div class="info-value" id="alertStatus">---</div>
                </div>
            </div>
            
            <div class="timestamp">
                Last updated: <span id="timestamp">---</span>
            </div>
        </div>
    </div>

    <script>
        function updateData() {
            fetch('/data')
                .then(response => response.json())
                .then(data => {
                    // Update gas value
                    document.getElementById('gasValue').textContent = data.gas;
                    document.getElementById('threshold').textContent = data.threshold;
                    
                    // Update status
                    let statusIndicator = document.querySelector('.status-indicator');
                    let statusText = document.getElementById('statusText');
                    let alertBanner = document.getElementById('alertBanner');
                    
                    if (data.gas < 100) {
                        statusText.textContent = 'Excellent';
                        statusIndicator.className = 'status-indicator status-safe';
                        alertBanner.style.display = 'none';
                    } else if (data.gas < data.threshold) {
                        statusText.textContent = 'Moderate';
                        statusIndicator.className = 'status-indicator status-warning';
                        alertBanner.style.display = 'none';
                    } else {
                        statusText.textContent = 'DANGER!';
                        statusIndicator.className = 'status-indicator status-danger';
                        alertBanner.style.display = 'block';
                    }
                    
                    // Update alert status
                    document.getElementById('alertStatus').textContent = 
                        data.alertActive ? 'ACTIVE' : 'Inactive';
                    
                    // Update timestamp
                    document.getElementById('timestamp').textContent = 
                        new Date().toLocaleString();
                })
                .catch(error => {
                    console.error('Error fetching data:', error);
                    document.getElementById('gasValue').textContent = 'ERROR';
                });
        }
        
        // Update every 2 seconds
        updateData();
        setInterval(updateData, 2000);
    </script>
</body>
</html>
  )rawliteral";
  
  server.send(200, "text/html", html);
}

// Serve JSON data
void handleData() {
  String json = "{";
  json += "\"gas\":" + String(gasValue) + ",";
  json += "\"threshold\":" + String(gasThreshold) + ",";
  json += "\"alertActive\":" + String(alertTriggered ? "true" : "false");
  json += "}";
  
  server.send(200, "application/json", json);
}

// ==================== GSM FUNCTIONS ====================

void initGSM() {
  sendCommand("AT");
  sendCommand("AT+CMGF=1");
  sendCommand("AT+CNMI=2,2,0,0,0");
  Serial.println("GSM Ready.");
}

void sendAlertSMS(int value) {
  Serial.println("Sending SMS...");
  String msg = "ALERT! Gas detected: " + String(value) + ". Reply STOP to cancel call.";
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
}

void checkSMSReply() {
  if (gsm.available()) {
    String response = gsm.readString();
    Serial.println("GSM Raw Data: " + response);
    
    // Only check for STOP in actual incoming SMS (+CMT: header)
    if (response.indexOf("+CMT:") != -1) {
      if (response.indexOf("STOP") != -1 || response.indexOf("stop") != -1) {
        Serial.println("✓ STOP received! Call cancelled.");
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
  Serial.println("Call ended.");
}

void sendCommand(String cmd) {
  gsm.println(cmd);
  delay(1000);
  while (gsm.available()) {
    Serial.write(gsm.read());
  }
}
