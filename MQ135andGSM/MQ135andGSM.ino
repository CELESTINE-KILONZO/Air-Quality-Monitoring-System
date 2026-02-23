#include <HardwareSerial.h>

// ---------------- GSM CONFIG ----------------
#define GSM_RX 4
#define GSM_TX 5
HardwareSerial gsm(2);  // ✅ FIXED: Just pass UART number (2 = Serial2)

// ---------------- MQ135 ----------------
#define MQ135_PIN 21
int gasValue = 0;
int gasThreshold = 350;   // Adjust after calibration

// ---------------- PHONE NUMBERS ----------------
String number1 = "+254791199606";
String number2 = "+254791XXXXXX";  // ✅ Added country code

// ---------------- TIMING ----------------
unsigned long smsWaitTime = 60000; // 60 seconds wait for reply
unsigned long smsSentTime;
bool alertTriggered = false;
bool replyReceived = false;

// ------------------------------------------------
void setup() {
  Serial.begin(9600);
  
  // ✅ FIXED: Specify pins in begin(), not in constructor
  gsm.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);
  
  delay(3000);
  Serial.println("System Initializing...");
  initGSM();
}

void loop() {
  gasValue = analogRead(MQ135_PIN);
  Serial.print("MQ135 Gas Value: ");
  Serial.println(gasValue);

  if (gasValue >= gasThreshold && !alertTriggered) {
    sendAlertSMS();
    smsSentTime = millis();
    alertTriggered = true;
  }

  if (alertTriggered && !replyReceived) {
    checkSMSReply();
    if (millis() - smsSentTime >= smsWaitTime) {
      Serial.println("No SMS reply. Initiating CALL...");
      makeCall(number1);
      delay(15000);
      makeCall(number2);
      alertTriggered = false;  // reset system
    }
  }

  delay(2000);
}

// ---------------- GSM FUNCTIONS ----------------
void initGSM() {
  sendCommand("AT");
  sendCommand("AT+CMGF=1");      // SMS text mode
  sendCommand("AT+CNMI=1,2,0,0,0"); // Direct SMS to serial
}

void sendAlertSMS() {
  Serial.println("HARMFUL GAS DETECTED! Sending SMS alerts...");
  sendSMS(number1, "ALERT! Harmful gas detected. Reply to cancel emergency call.");
  delay(2000);
  sendSMS(number2, "ALERT! Harmful gas detected. Reply to cancel emergency call.");
}

void sendSMS(String number, String message) {
  gsm.print("AT+CMGS=\"");
  gsm.print(number);
  gsm.println("\"");
  delay(1000);
  gsm.print(message);
  delay(500);
  gsm.write(26); // CTRL+Z
  delay(3000);
}

void checkSMSReply() {
  if (gsm.available()) {
    String response = gsm.readString();
    Serial.println("Incoming Message:");
    Serial.println(response);
    if (response.indexOf("OK") != -1 || response.length() > 5) {
      Serial.println("Reply received. Emergency call cancelled.");
      replyReceived = true;
      alertTriggered = false;
    }
  }
}

void makeCall(String number) {
  Serial.print("Calling ");
  Serial.println(number);
  gsm.print("ATD");
  gsm.print(number);
  gsm.println(";");
  delay(20000); // Wait for call to connect
  gsm.println("ATH"); // Hang up
}

void sendCommand(String cmd) {
  gsm.println(cmd);
  delay(1000);
  while (gsm.available()) {
    Serial.write(gsm.read());
  }
}
