#include <Arduino.h>
#line 1 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
/*
  Vehicle safety system with GSM (pins 2,3) and GPS (pins 4,5)
*/

#include <SoftwareSerial.h>
#include <TinyGPS.h>

// ---------------- PINS ----------------
#define ALCOHOL_SENSOR A0
#define IR_DROWSY 6
#define SEATBELT_BUTTON 5
#define BUZZER 13
#define RELAY 8
#define LED_GREEN 11
#define LED_RED 12

// ---------------- SERIAL PINS ----------------
// GSM: RX=2, TX=3
const uint8_t gsmRXPin = 2;   // Arduino pin 2 <- GSM TX
const uint8_t gsmTXPin = 3;   // Arduino pin 3 -> GSM RX

// GPS: RX=4, TX=5
const uint8_t gpsRXPin = 4;   // Arduino pin 4 <- GPS TX
const uint8_t gpsTXPin = 5;   // Arduino pin 5 -> GPS RX

SoftwareSerial gsmSerial(gsmRXPin, gsmTXPin);  // GSM on pins 2,3
SoftwareSerial gpsSerial(gpsRXPin, gpsTXPin);  // GPS on pins 4,5
TinyGPS gps;

const int ALCOHOL_ADC_THRESHOLD = 450;
const int IR_ACTIVE_STATE = LOW;
const unsigned long MAX_WAIT_CLEAR_MS = 30000UL;
String phone_number = "+251905009386"; // Change to your number

// ---------------- GSM Functions ----------------
#line 36 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
String readGsmResponse(unsigned long timeoutMs);
#line 89 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
bool initGSM();
#line 178 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
bool isNetworkRegistered();
#line 300 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
String getGPSLocation();
#line 337 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
void initGPS();
#line 366 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
int readAlcoholSensor();
#line 375 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
void setSafeMode(bool safe);
#line 388 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
void alertBuzzer();
#line 394 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
void setup();
#line 445 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
void loop();
#line 36 "C:\\Users\\hp\\OneDrive - Jimma University\\Documents\\Arduino\\cbtpfoursimulation\\cbtpfoursimulation.ino"
String readGsmResponse(unsigned long timeoutMs) {
  unsigned long start = millis();
  String resp = "";
  while (millis() - start < timeoutMs) {
    if (gsmSerial.available()) {
      char c = (char)gsmSerial.read();
      resp += c;
    }
  }
  return resp;
}

bool sendGsmCommand(const String &cmd, const String &expected = "OK", unsigned long timeoutMs = 2000) {
  Serial.print("> GSM TX: ");
  Serial.println(cmd);
  
  // Clear buffer first
  while (gsmSerial.available()) gsmSerial.read();
  
  // Send command with CR+LF
  gsmSerial.print(cmd);
  gsmSerial.print("\r\n");
  
  // Wait for response
  unsigned long start = millis();
  String response = "";
  
  while (millis() - start < timeoutMs) {
    if (gsmSerial.available()) {
      char c = (char)gsmSerial.read();
      response += c;
      
      // Check if we have the expected response
      if (response.indexOf(expected) >= 0) {
        Serial.print("< GSM RX: ");
        Serial.println(response);
        return true;
      }
      
      // Also check for ERROR
      if (response.indexOf("ERROR") >= 0) {
        Serial.print("< GSM RX (ERROR): ");
        Serial.println(response);
        return false;
      }
    }
  }
  
  Serial.print("< GSM RX (Timeout): ");
  Serial.println(response);
  return false;
}

bool initGSM() {
  Serial.println("Initializing GSM module (pins 2,3)...");
  
  // Start with 9600 baud
  gsmSerial.begin(9600);
  delay(2000); // Give GSM time to power up
  
  // Send AT command multiple times to wake up module
  bool gsmReady = false;
  for (int i = 0; i < 10; i++) {
    Serial.print("AT attempt ");
    Serial.println(i + 1);
    
    gsmSerial.print("AT\r\n");
    delay(500);
    
    if (gsmSerial.available()) {
      String resp = readGsmResponse(1000);
      Serial.print("Response: ");
      Serial.println(resp);
      
      if (resp.indexOf("OK") >= 0) {
        Serial.println("GSM module responding with OK!");
        gsmReady = true;
        break;
      }
    }
    delay(1000);
  }
  
  if (!gsmReady) {
    // Try auto-baud detection
    Serial.println("Trying auto-baud detection...");
    long baudRates[] = {9600, 115200, 57600, 38400, 19200, 4800};
    
    for (int i = 0; i < 6; i++) {
      Serial.print("Trying baud: ");
      Serial.println(baudRates[i]);
      
      gsmSerial.begin(baudRates[i]);
      delay(100);
      
      gsmSerial.print("AT\r\n");
      delay(500);
      
      if (gsmSerial.available()) {
        String resp = readGsmResponse(1000);
        if (resp.indexOf("OK") >= 0) {
          Serial.print("Found baud: ");
          Serial.println(baudRates[i]);
          
          // If not 9600, set to 9600
          if (baudRates[i] != 9600) {
            String cmd = "AT+IPR=9600";
            gsmSerial.print(cmd + "\r\n");
            delay(500);
            gsmSerial.begin(9600);
            delay(500);
          }
          gsmReady = true;
          break;
        }
      }
    }
  }
  
  if (gsmReady) {
    Serial.println("GSM module initialized successfully!");
    
    // Turn off echo for cleaner output
    sendGsmCommand("ATE0");
    
    // Check signal quality
    sendGsmCommand("AT+CSQ");
    
    // Check network registration
    sendGsmCommand("AT+CREG?");
    
    return true;
  } else {
    Serial.println("GSM module not responding! Check connections:");
    Serial.println("GSM TX -> Arduino pin 2 (RX)");
    Serial.println("GSM RX -> Arduino pin 3 (TX)");
    Serial.println("GSM VCC -> 5V (2A capable power supply)");
    Serial.println("GSM GND -> GND");
    return false;
  }
}

bool isNetworkRegistered() {
  gsmSerial.print("AT+CREG?\r\n");
  delay(500);
  
  if (gsmSerial.available()) {
    String resp = readGsmResponse(2000);
    Serial.print("Network status: ");
    Serial.println(resp);
    
    if (resp.indexOf("+CREG: 0,1") >= 0 || resp.indexOf("+CREG: 0,5") >= 0 ||
        resp.indexOf("+CREG: 1,1") >= 0 || resp.indexOf("+CREG: 1,5") >= 0) {
      return true;
    }
  }
  return false;
}

bool sendSMSWithLocation(const String &alertType, int sensorValue = 0) {
  Serial.println("=== SENDING ALERT SMS ===");
  
  // 1. Get GPS location
  String location = getGPSLocation();
  Serial.print("Location: ");
  Serial.println(location);
  
  // 2. Prepare message
  String message = "";
  if (alertType == "ALCOHOL") {
    message = "ALERT: Alcohol Detected! \n";
    message += "Alcohol Level: " + String(sensorValue) + "\n";
  } else if (alertType == "DROWSY") {
    message = "ALERT: Driver Drowsiness Detected! \n";
  } else if (alertType == "SEATBELT") {
    message = "ALERT: Seatbelt Not Fastened! \n";
  }
  
  message += "Location: " + location + "\n";
  message += "Vehicle Safety System";
  
  Serial.print("Message: ");
  Serial.println(message);
  
  // 3. Send SMS
  // Check GSM connection
  if (!sendGsmCommand("AT")) {
    Serial.println("GSM not responding, trying to reconnect...");
    if (!sendGsmCommand("AT")) {
      Serial.println("Failed to connect to GSM");
      return false;
    }
  }
  
  // Set SMS to text mode
  if (!sendGsmCommand("AT+CMGF=1")) {
    Serial.println("Failed to set text mode");
    return false;
  }
  
  // Set character set
  sendGsmCommand("AT+CSCS=\"GSM\"");
  
  // Set recipient number
  Serial.print("Sending to: ");
  Serial.println(phone_number);
  
  // Send CMGS command
  String cmd = "AT+CMGS=\"" + phone_number + "\"";
  Serial.print("> ");
  Serial.println(cmd);
  
  gsmSerial.print(cmd + "\r\n");
  delay(1500);
  
  // Wait for > prompt
  unsigned long startTime = millis();
  bool gotPrompt = false;
  while (millis() - startTime < 5000) {
    if (gsmSerial.available()) {
      char c = (char)gsmSerial.read();
      Serial.write(c); // Echo to serial
      if (c == '>') {
        gotPrompt = true;
        Serial.println("\nGot > prompt");
        break;
      }
    }
  }
  
  if (!gotPrompt) {
    Serial.println("\nNo > prompt received");
    return false;
  }
  
  // Send message
  gsmSerial.print(message);
  delay(100);
  
  // Send Ctrl+Z to end (ASCII 26)
  gsmSerial.write(26);
  gsmSerial.print("\r\n");
  
  Serial.println("Message sent, waiting for confirmation...");
  
  // Wait for response
  delay(3000);
  String resp = readGsmResponse(10000);
  Serial.print("SMS Response: ");
  Serial.println(resp);
  
  if (resp.indexOf("+CMGS") >= 0 || resp.indexOf("OK") >= 0) {
    Serial.println("SMS sent successfully!");
    return true;
  } else if (resp.indexOf("ERROR") >= 0) {
    Serial.println("SMS send error");
    return false;
  } else {
    Serial.println("No confirmation received");
    return false;
  }
}

// ---------------- GPS Functions ----------------
String getGPSLocation() {
  Serial.println("Getting GPS location...");
  gpsSerial.listen(); // Switch to GPS serial
  
  unsigned long start = millis();
  bool newData = false;
  
  // Listen for GPS data for 5 seconds
  while (millis() - start < 5000) {
    while (gpsSerial.available()) {
      char c = (char)gpsSerial.read();
      if (gps.encode(c)) {
        newData = true;
      }
    }
  }
  
  if (newData) {
    float lat, lon;
    unsigned long age;
    gps.f_get_position(&lat, &lon, &age);
    
    if (lat != TinyGPS::GPS_INVALID_F_ANGLE && lon != TinyGPS::GPS_INVALID_F_ANGLE && age < 5000) {
      // Format: Google Maps link
      String location = "http://maps.google.com/maps?q=";
      location += String(lat, 6);
      location += ",";
      location += String(lon, 6);
      return location;
    }
  }
  
  // Return dummy location for testing if GPS not available
  // In real use, you might want to return "Location unavailable"
  return "http://maps.google.com/maps?q=9.0300,38.7400"; // Default: Addis Ababa coordinates
}

void initGPS() {
  Serial.println("Initializing GPS (pins 4,5)...");
  gpsSerial.begin(9600);
  delay(1000);
  
  // Check if GPS is sending data
  unsigned long start = millis();
  bool gpsDetected = false;
  
  while (millis() - start < 3000) {
    if (gpsSerial.available()) {
      char c = (char)gpsSerial.read();
      Serial.write(c); // Echo GPS data
      gpsDetected = true;
    }
  }
  
  if (gpsDetected) {
    Serial.println("\nGPS module detected!");
  } else {
    Serial.println("\nNo GPS data received. Check connections:");
    Serial.println("GPS TX -> Arduino pin 4 (RX)");
    Serial.println("GPS RX -> Arduino pin 5 (TX)");
    Serial.println("GPS VCC -> 3.3V or 5V");
    Serial.println("GPS GND -> GND");
  }
}

// ---------------- Sensor Functions ----------------
int readAlcoholSensor() {
  int sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(ALCOHOL_SENSOR);
    delay(10);
  }
  return sum / 8;
}

void setSafeMode(bool safe) {
  if (safe) {
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, LOW);
    digitalWrite(RELAY, HIGH); // Motor ON
    noTone(BUZZER);
  } else {
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_RED, HIGH);
    digitalWrite(RELAY, LOW);  // Motor OFF
  }
}

void alertBuzzer() {
  tone(BUZZER, 2000, 500);
  delay(600);
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(9600);
  Serial.println("========================================");
  Serial.println("VEHICLE SAFETY SYSTEM WITH GSM & GPS");
  Serial.println("GSM: Pins 2(RX), 3(TX)");
  Serial.println("GPS: Pins 4(RX), 5(TX)");
  Serial.println("========================================");
  
  // Initialize pins
  pinMode(IR_DROWSY, INPUT_PULLUP);
  pinMode(SEATBELT_BUTTON, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  pinMode(RELAY, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  
  // Initial state - SAFE
  digitalWrite(RELAY, HIGH); // Motor ON
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);
  noTone(BUZZER);
  
  // Initialize GPS
  initGPS();
  
  // Initialize GSM
  bool gsmInitialized = initGSM();
  
  if (gsmInitialized) {
    // Check network
    if (isNetworkRegistered()) {
      Serial.println("GSM: Network registered ✓");
    } else {
      Serial.println("GSM: Waiting for network...");
      // Try to wait for network
      for (int i = 0; i < 10; i++) {
        if (isNetworkRegistered()) {
          Serial.println("GSM: Network registered now ✓");
          break;
        }
        delay(2000);
      }
    }
  }
  
  Serial.println("\nSystem Ready!");
  Serial.println("Monitoring sensors...");
  Serial.println("========================================");
}

// ---------------- MAIN LOOP ----------------
void loop() {
  // Read all sensors
  int alcoholValue = readAlcoholSensor();
  bool alcoholDetected = alcoholValue > ALCOHOL_ADC_THRESHOLD;
  bool drowsyDetected = digitalRead(IR_DROWSY) == IR_ACTIVE_STATE;
  bool seatbeltFastened = digitalRead(SEATBELT_BUTTON) == LOW; // LOW when pressed
  
  // Display sensor readings
  Serial.print("Sensors: ");
  Serial.print("Alcohol=");
  Serial.print(alcoholValue);
  Serial.print(" (");
  Serial.print(alcoholDetected ? "HIGH" : "OK");
  Serial.print(") | IR=");
  Serial.print(digitalRead(IR_DROWSY));
  Serial.print(" (");
  Serial.print(drowsyDetected ? "DROWSY" : "AWAKE");
  Serial.print(") | Seatbelt=");
  Serial.println(seatbeltFastened ? "FASTENED" : "OPEN");
  
  // Check for unsafe conditions
  if (alcoholDetected) {
    Serial.println("!!! ALCOHOL DETECTED !!!");
    setSafeMode(false);
    
    // Send SMS with location
    if (sendSMSWithLocation("ALCOHOL", alcoholValue)) {
      Serial.println("Alcohol alert SMS sent successfully");
    } else {
      Serial.println("Failed to send alcohol alert SMS");
    }
    
    // Wait for alcohol level to drop
    unsigned long alertStart = millis();
    while (millis() - alertStart < MAX_WAIT_CLEAR_MS) {
      alertBuzzer();
      
      // Check current alcohol level
      int currentAlcohol = readAlcoholSensor();
      if (currentAlcohol <= ALCOHOL_ADC_THRESHOLD) {
        Serial.println("Alcohol level returned to normal");
        break;
      }
      
      // Update display every 5 seconds
      if ((millis() - alertStart) % 5000 < 100) {
        Serial.print("Waiting... Alcohol=");
        Serial.println(currentAlcohol);
      }
    }
    
    // Clear alert state
    setSafeMode(true);
    Serial.println("System reset to normal");
    
  } else if (drowsyDetected) {
    Serial.println("!!! DROWSINESS DETECTED !!!");
    setSafeMode(false);
    
    // Send SMS with location
    if (sendSMSWithLocation("DROWSY")) {
      Serial.println("Drowsiness alert SMS sent successfully");
    } else {
      Serial.println("Failed to send drowsiness alert SMS");
    }
    
    // Wait for driver to wake up
    unsigned long alertStart = millis();
    while (millis() - alertStart < MAX_WAIT_CLEAR_MS) {
      alertBuzzer();
      
      if (digitalRead(IR_DROWSY) != IR_ACTIVE_STATE) {
        Serial.println("Driver awake");
        break;
      }
    }
    
    // Clear alert state
    setSafeMode(true);
    Serial.println("System reset to normal");
    
  } else if (!seatbeltFastened) {
    Serial.println("!!! SEATBELT NOT FASTENED !!!");
    setSafeMode(false);
    
    // Send SMS with location
    if (sendSMSWithLocation("SEATBELT")) {
      Serial.println("Seatbelt alert SMS sent successfully");
    } else {
      Serial.println("Failed to send seatbelt alert SMS");
    }
    
    // Wait for seatbelt to be fastened
    unsigned long alertStart = millis();
    while (millis() - alertStart < MAX_WAIT_CLEAR_MS) {
      alertBuzzer();
      
      if (digitalRead(SEATBELT_BUTTON) == LOW) {
        Serial.println("Seatbelt fastened");
        break;
      }
    }
    
    // Clear alert state
    setSafeMode(true);
    Serial.println("System reset to normal");
    
  } else {
    // All conditions safe
    setSafeMode(true);
  }
  
  // Small delay between loops
  delay(1000);
}
