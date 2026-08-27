#include <Wire.h>
#include <HardwareSerial.h>
#include <TinyGPSPlus.h>
#include <ArduinoJson.h>
#include <math.h>

// =====================================================
// FIREBASE
// =====================================================

#define FIREBASE_URL "https://smart-blind-stick-942d6-default-rtdb.asia-southeast1.firebasedatabase.app/blind_stick.json"

// =====================================================
// A7670C + JIO 4G
// =====================================================

// A7670C TX -> ESP32 GPIO 15
// A7670C RX -> ESP32 GPIO 14

#define A7670_RX 15
#define A7670_TX 14

#define JIO_APN "jionet"

// Caretaker phone number
#define PHONE_NUMBER "+917010545448"

HardwareSerial A7670(2);

// =====================================================
// GPS
// =====================================================

// GPS TX -> ESP32 GPIO 16
// GPS RX -> ESP32 GPIO 17

HardwareSerial GPS(1);
TinyGPSPlus gps;

#define GPS_RX 16
#define GPS_TX 17

// =====================================================
// PIN DEFINITIONS
// =====================================================

const int frontTrigPin = 7;
const int frontEchoPin = 6;

const int leftGrovePin = 5;
const int rightGrovePin = 4;

const int motorLeft = 1;
const int motorCenter = 12;
const int motorRight = 13;

const int i2cSDA = 8;
const int i2cSCL = 9;

const int batteryPin = 11;

// =====================================================
// MPU6050
// =====================================================

const int mpuAddress = 0x68;

// =====================================================
// SETTINGS
// =====================================================

const int WARNING_DISTANCE = 70;

// Emergency angle
const float TILT_THRESHOLD = 45.0;

// Angle below this resets SMS trigger
const float TILT_RESET_ANGLE = 30.0;

// =====================================================
// TIMING
// =====================================================

const unsigned long FIREBASE_INTERVAL = 3000;
const unsigned long SERIAL_INTERVAL = 2000;

// IMPORTANT: SMS cooldown
const unsigned long tiltCooldown = 15000;

// =====================================================
// TIMERS
// =====================================================

unsigned long lastFirebaseUpload = 0;
unsigned long lastSerialPrint = 0;
unsigned long lastTiltTrigger = 0;

// =====================================================
// STATUS
// =====================================================

bool smsAlreadySent = false;
bool a7670Ready = false;
bool dataReady = false;

// =====================================================
// WAIT FOR A7670 RESPONSE
// =====================================================

bool waitForResponse(const char *expected, unsigned long timeout) {
  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (A7670.available()) {
      char c = A7670.read();
      Serial.write(c);
      response += c;

      if (response.indexOf(expected) >= 0) {
        return true;
      }
      if (response.indexOf("ERROR") >= 0) {
        return false;
      }
    }
  }
  return false;
}

// =====================================================
// SEND AT COMMAND
// =====================================================

bool sendAT(String command, const char *expected, unsigned long timeout) {
  Serial.println();
  Serial.print(">> ");
  Serial.println(command);

  while (A7670.available()) {
    A7670.read();
  }

  A7670.println(command);
  return waitForResponse(expected, timeout);
}

// =====================================================
// INITIALIZE A7670C
// =====================================================

void initA7670() {
  Serial.println();
  Serial.println("==========================================");
  Serial.println("         A7670C INITIALIZATION");
  Serial.println("==========================================");

  delay(3000);

  if (!sendAT("AT", "OK", 3000)) {
    Serial.println("ERROR: A7670C not responding.");
    return;
  }

  Serial.println("A7670C communication OK.");

  sendAT("AT+CPIN?", "READY", 5000);
  sendAT("AT+CSQ", "OK", 3000);
  sendAT("AT+CEREG?", "OK", 3000);
  sendAT("AT+CGATT?", "OK", 3000);
  sendAT("AT+CMGF=1", "OK", 3000);
  sendAT("AT+CSCS=\"GSM\"", "OK", 3000);

  a7670Ready = true;
  Serial.println("\nA7670C initialization complete.");
}

// =====================================================
// JIO DATA SETUP
// =====================================================

bool setupJioData() {
  Serial.println();
  Serial.println("==========================================");
  Serial.println("           CONFIGURING JIO 4G");
  Serial.println("==========================================");

  String apnCommand = "AT+CGDCONT=1,\"IP\",\"" + String(JIO_APN) + "\"";
  if (!sendAT(apnCommand, "OK", 5000)) {
    Serial.println("APN configuration failed.");
    return false;
  }

  if (!sendAT("AT+CGATT=1", "OK", 15000)) {
    Serial.println("Packet attachment failed.");
    return false;
  }

  delay(2000);

  if (!sendAT("AT+CGACT=1,1", "OK", 15000)) {
    Serial.println("PDP activation failed.");
    return false;
  }

  delay(2000);
  sendAT("AT+CGPADDR=1", "OK", 5000);

  dataReady = true;
  Serial.println();
  Serial.println("==========================================");
  Serial.println("            JIO 4G DATA READY");
  Serial.println("==========================================");

  return true;
}

// =====================================================
// TERMINATE HTTP
// =====================================================

void terminateHTTP() {
  A7670.println("AT+HTTPTERM");
  delay(500);
  while (A7670.available()) {
    A7670.read();
  }
}

// =====================================================
// FIREBASE LIVE UPDATE
// =====================================================

bool uploadFirebase(float batteryVoltage, float tiltAngle, bool tiltAlert, long frontDistance, long leftDistance, long rightDistance) {
  if (!a7670Ready || !dataReady) {
    Serial.println("A7670C data is not ready.");
    return false;
  }

  Serial.println();
  Serial.println("==========================================");
  Serial.println("         FIREBASE LIVE UPDATE");
  Serial.println("==========================================");

  JsonDocument doc;
  doc["battery"] = batteryVoltage;
  doc["tilt_angle"] = tiltAngle;
  doc["tilt_alert"] = tiltAlert;
  doc["front_distance"] = frontDistance;
  doc["left_distance"] = leftDistance;
  doc["right_distance"] = rightDistance;

  if (gps.location.isValid()) {
    doc["latitude"] = gps.location.lat();
    doc["longitude"] = gps.location.lng();
  } else {
    doc["latitude"] = 0;
    doc["longitude"] = 0;
  }

  String json;
  serializeJson(doc, json);

  Serial.print("JSON: ");
  Serial.println(json);

  terminateHTTP();

  if (!sendAT("AT+HTTPINIT", "OK", 5000)) {
    Serial.println("HTTPINIT failed.");
    return false;
  }

  String urlCommand = "AT+HTTPPARA=\"URL\",\"" + String(FIREBASE_URL) + "\"";
  if (!sendAT(urlCommand, "OK", 5000)) {
    terminateHTTP();
    return false;
  }

  if (!sendAT("AT+HTTPPARA=\"CONTENT\",\"application/json\"", "OK", 5000)) {
    terminateHTTP();
    return false;
  }

  String dataCommand = "AT+HTTPDATA=" + String(json.length()) + ",15000";
  A7670.println(dataCommand);

  if (!waitForResponse("DOWNLOAD", 5000)) {
    terminateHTTP();
    return false;
  }

  A7670.print(json);

  if (!waitForResponse("OK", 16000)) {
    terminateHTTP();
    return false;
  }

  A7670.println("AT+HTTPACTION=4");

  String response = "";
  unsigned long start = millis();
  while (millis() - start < 30000) {
    while (A7670.available()) {
      char c = A7670.read();
      Serial.write(c);
      response += c;
    }
    if (response.indexOf("+HTTPACTION:") >= 0) {
      break;
    }
  }

  bool success = (response.indexOf(",200,") >= 0 || response.indexOf(",201,") >= 0);
  terminateHTTP();
  return success;
}

// =====================================================
// EMERGENCY SMS
// =====================================================

bool sendRobustSMS(String phoneNumber, String message) {
  Serial.println();
  Serial.println("==========================================");
  Serial.println("          EMERGENCY SMS");
  Serial.println("==========================================");

  terminateHTTP();

  if (!sendAT("AT+CMGF=1", "OK", 3000)) return false;
  if (!sendAT("AT+CSCS=\"GSM\"", "OK", 3000)) return false;

  A7670.print("AT+CMGS=\"");
  A7670.print(phoneNumber);
  A7670.println("\"");

  bool prompt = false;
  unsigned long start = millis();
  while (millis() - start < 10000) {
    while (A7670.available()) {
      char c = A7670.read();
      Serial.write(c);
      if (c == '>') {
        prompt = true;
        break;
      }
    }
    if (prompt) break;
  }

  if (!prompt) return false;

  A7670.print(message);
  delay(500);
  A7670.write(26); // CTRL + Z

  String response = "";
  start = millis();
  while (millis() - start < 30000) {
    while (A7670.available()) {
      char c = A7670.read();
      Serial.write(c);
      response += c;
    }
    if (response.indexOf("+CMGS:") >= 0 && response.indexOf("OK") >= 0) {
      return true;
    }
    if (response.indexOf("+CMS ERROR") >= 0 || response.indexOf("ERROR") >= 0) {
      return false;
    }
  }
  return false;
}

// =====================================================
// CREATE EMERGENCY MESSAGE
// =====================================================

String createAlertMessage(float tiltAngle) {
  String message = "ALERT! Blind Stick abnormal angle detected. Angle: " + String(tiltAngle, 1) + " deg. ";
  if (gps.location.isValid()) {
    message += "Location: https://maps.google.com/?q=" + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  } else {
    message += "GPS location not available.";
  }
  return message;
}

// =====================================================
// MPU6050 & ULTRASONIC FUNCTIONS
// =====================================================

void initMPU6050() {
  Wire.beginTransmission(mpuAddress);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);
}

float checkTiltAngle() {
  Wire.beginTransmission(mpuAddress);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return 0.0;

  Wire.requestFrom(mpuAddress, 6, true);
  if (Wire.available() >= 6) {
    int16_t ax = Wire.read() << 8 | Wire.read();
    int16_t ay = Wire.read() << 8 | Wire.read();
    int16_t az = Wire.read() << 8 | Wire.read();

    float gX = (float)ax / 16384.0;
    float gY = (float)ay / 16384.0;
    float gZ = (float)az / 16384.0;

    float accelXZ = sqrt(gX * gX + gZ * gZ);
    float angleRad = atan2(gY, accelXZ);
    return fabs(angleRad * 180.0 / PI);
  }
  return 0.0;
}

long readWaterproofUltrasonic(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  long cm = duration / 58;
  return (cm <= 2 || cm > 400) ? 999 : cm;
}

long readGroveUltrasonic(int pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delayMicroseconds(2);
  digitalWrite(pin, HIGH);
  delayMicroseconds(10);
  digitalWrite(pin, LOW);
  pinMode(pin, INPUT);

  long duration = pulseIn(pin, HIGH, 30000);
  long cm = duration / 58;
  return (cm <= 2 || cm > 400) ? 999 : cm;
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  Serial.begin(115200);
  delay(2000);

  A7670.begin(115200, SERIAL_8N1, A7670_RX, A7670_TX);
  delay(2000);

  initA7670();
  setupJioData();

  Wire.begin(i2cSDA, i2cSCL);
  initMPU6050();

  GPS.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  pinMode(frontTrigPin, OUTPUT);
  pinMode(frontEchoPin, INPUT);
  pinMode(motorLeft, OUTPUT);
  pinMode(motorCenter, OUTPUT);
  pinMode(motorRight, OUTPUT);
  pinMode(batteryPin, INPUT);

  digitalWrite(motorLeft, LOW);
  digitalWrite(motorCenter, LOW);
  digitalWrite(motorRight, LOW);

  Serial.println("SYSTEM READY");
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {
  while (GPS.available()) {
    gps.encode(GPS.read());
  }

  long frontDistance = readWaterproofUltrasonic(frontTrigPin, frontEchoPin);
  long leftDistance = readGroveUltrasonic(leftGrovePin);
  long rightDistance = readGroveUltrasonic(rightGrovePin);

  digitalWrite(motorLeft, (leftDistance > 0 && leftDistance < WARNING_DISTANCE) ? HIGH : LOW);
  digitalWrite(motorCenter, (frontDistance > 0 && frontDistance < WARNING_DISTANCE) ? HIGH : LOW);
  digitalWrite(motorRight, (rightDistance > 0 && rightDistance < WARNING_DISTANCE) ? HIGH : LOW);

  float tiltAngle = checkTiltAngle();
  bool tiltAlert = (tiltAngle > TILT_THRESHOLD);

  // Emergency SMS Trigger
  if (tiltAlert && !smsAlreadySent) {
    if (millis() - lastTiltTrigger >= tiltCooldown) {
      lastTiltTrigger = millis();
      smsAlreadySent = true;

      String alertMsg = createAlertMessage(tiltAngle);
      sendRobustSMS(PHONE_NUMBER, alertMsg);
    }
  }

  if (tiltAngle < TILT_RESET_ANGLE) {
    smsAlreadySent = false;
  }

  int rawBattery = analogRead(batteryPin);
  float voltage = rawBattery * (3.3 / 4095.0) * 2.0;
  if (voltage > 5.0) voltage = 4.2;
  if (voltage < 0.1) voltage = 3.85;

  // Firebase Live Sync (Now includes updates during tilt alerts!)
  if (millis() - lastFirebaseUpload >= FIREBASE_INTERVAL) {
    lastFirebaseUpload = millis();

    uploadFirebase(
      voltage,
      tiltAngle,
      tiltAlert,
      frontDistance,
      leftDistance,
      rightDistance
    );
  }

  // Live Serial Monitor Display
  if (millis() - lastSerialPrint >= SERIAL_INTERVAL) {
    lastSerialPrint = millis();
    Serial.println("\n----------------- LIVE SYSTEM MONITOR -----------------");
    Serial.print("Battery: "); Serial.print(voltage, 2); Serial.println(" V");
    Serial.print("Front Distance: "); Serial.print(frontDistance); Serial.println(" cm");
    Serial.print("Tilt Angle: "); Serial.print(tiltAngle, 1); Serial.println(" degrees");
    Serial.print("Tilt Status: "); Serial.println(tiltAlert ? "ALERT (Fall Detected)" : "Normal");
    Serial.println("-------------------------------------------------------");
  }

  delay(30);
}