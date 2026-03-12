/*
   ESP32 GPS Raw Data Reader
*/

HardwareSerial ss(2);   // use UART2

void setup() {
  Serial.begin(115200);     // serial monitor
  ss.begin(9600, SERIAL_8N1, 16, 17);  
  // RX = 16  TX = 17

  Serial.println("GPS Started...");
}

void loop() {
  while (ss.available() > 0) {
    byte gpsData = ss.read();
    Serial.write(gpsData);
  }
}
