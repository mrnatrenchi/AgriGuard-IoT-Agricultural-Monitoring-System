/*
 * AgriGuard — IoT-Based Agricultural Monitoring & Security System
 * Board: ESP8266 (NodeMCU) · Platform: Blynk IoT
 *
 * SETUP: Copy your own Blynk template ID, template name, auth token,
 * and Wi-Fi credentials into the placeholders below before uploading.
 * Never commit real credentials to a public repository.
 */

#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "AgriGuard"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Servo.h>

// -------------------- CREDENTIALS --------------------
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// -------------------- PIN DEFINITIONS --------------------
const int trigPin   = 5;    // D1
const int echoPin   = 4;    // D2
const int ldrPin    = 12;   // D6
const int servoPin  = 14;   // D5
const int buzzerPin = 2;    // D4
const int blueLed   = 13;   // D7
const int redLed    = 15;   // D8
const int waterPin  = A0;

// -------------------- SETTINGS --------------------
const int intruderThreshold = 30;
const int sweepInterval = 1000;

// -------------------- VARIABLES --------------------
bool intruderDetected = false;
bool manualSensorOff = false;
bool floodNotified = false;
bool intruderNotified = false;

long minDist = 999;
unsigned long lastSweepTime = 0;

WidgetLCD blynkLcd(V0);
Servo radarServo;

// -------------------- BLYNK MANUAL SWITCH --------------------
BLYNK_WRITE(V3) {
  int pinValue = param.asInt();
  manualSensorOff = (pinValue == 0);

  if (manualSensorOff) {
    noTone(buzzerPin);
    digitalWrite(redLed, LOW);
    radarServo.write(90);
    blynkLcd.clear();
    blynkLcd.print(0, 0, "System: MAN-OFF ");
  }
}

// -------------------- SETUP --------------------
void setup() {
  Serial.begin(115200);

  pinMode(ldrPin, INPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(redLed, OUTPUT);
  pinMode(blueLed, OUTPUT);
  pinMode(buzzerPin, OUTPUT);

  Blynk.begin(auth, ssid, pass);

  radarServo.attach(servoPin);
  radarServo.write(90);

  blynkLcd.clear();
  blynkLcd.print(0, 0, "AgriGuard Online");
}

// -------------------- MAIN LOOP --------------------
void loop() {
  Blynk.run();
  unsigned long currentMillis = millis();

  // ---------------- WATER MONITORING ----------------
  int waterValue = analogRead(waterPin);
  int waterPercent = map(waterValue, 0, 1023, 0, 100);
  waterPercent = constrain(waterPercent, 0, 100);
  Blynk.virtualWrite(V1, waterPercent);

  // ---------------- WATER ALERTS & NOTIFS ----------------
  if (waterPercent >= 70) {
    digitalWrite(blueLed, HIGH);
    tone(buzzerPin, 500);

    if (!floodNotified) {
      String msg = "CRITICAL: Water level at " + String(waterPercent) + "%!";
      Blynk.logEvent("flood_alert", msg);
      floodNotified = true;
    }
  }
  else if (waterPercent >= 40) {
    // Synchronized Blue LED and Buzzer Beep
    if ((currentMillis / 500) % 2 == 0) {
      digitalWrite(blueLed, HIGH);
      tone(buzzerPin, 500);
    } else {
      digitalWrite(blueLed, LOW);
      if (!intruderDetected) noTone(buzzerPin);
    }
    floodNotified = false;
  }
  else {
    digitalWrite(blueLed, LOW);
    if (!intruderDetected || manualSensorOff) noTone(buzzerPin);
    floodNotified = false;
  }

  // ---------------- SECURITY RADAR ----------------
  int isDark = digitalRead(ldrPin);
  if (isDark == HIGH && !manualSensorOff) {
    if (currentMillis - lastSweepTime >= sweepInterval) {
      executeRadarScan();
      lastSweepTime = currentMillis;
    }
  }

  // ---------------- INTRUDER LOGIC & NOTIFS ----------------
  if (intruderDetected && !manualSensorOff && isDark == HIGH) {
    tone(buzzerPin, 1500);
    digitalWrite(redLed, HIGH);
    Blynk.virtualWrite(V2, 1);

    if (!intruderNotified) {
      String msg = "Intruder Alert! Distance: " + String(minDist) + "cm";
      Blynk.logEvent("intruder_alert", msg);
      intruderNotified = true;
    }
  } else {
    digitalWrite(redLed, LOW);
    Blynk.virtualWrite(V2, 0);
    intruderNotified = false;
  }

  yield();
}

// -------------------- RADAR SCAN (OPTIMIZED) --------------------
void executeRadarScan() {
  bool found = false;
  minDist = 999;
  blynkLcd.print(0, 1, "Scanning...     ");

  // Fast Forward Sweep (15 degree steps)
  for (int angle = 0; angle <= 180; angle += 15) {
    radarServo.write(angle);
    unsigned long startMove = millis();
    while (millis() - startMove < 80) { yield(); Blynk.run(); }

    long dist = getDistance();
    if (dist < intruderThreshold && dist > 1) {
      found = true;
      if (dist < minDist) minDist = dist;
    }
  }

  // Fast Backward Sweep
  for (int angle = 180; angle >= 0; angle -= 15) {
    radarServo.write(angle);
    unsigned long startMove = millis();
    while (millis() - startMove < 80) { yield(); Blynk.run(); }

    long dist = getDistance();
    if (dist < intruderThreshold && dist > 1) {
      found = true;
      if (dist < minDist) minDist = dist;
    }
  }

  intruderDetected = found;
  blynkLcd.clear();
  blynkLcd.print(0, 0, "AgriGuard Online");

  if (found) {
    blynkLcd.print(0, 1, "INTRUDER! ");
    blynkLcd.print(10, 1, String(minDist) + "cm");
  } else {
    blynkLcd.print(0, 1, "Status: Safe    ");
  }
}

// -------------------- DISTANCE FUNCTION --------------------
long getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Timeout at 20000us (~3 meters max) to keep loop snappy
  long duration = pulseIn(echoPin, HIGH, 20000);
  return (duration == 0) ? 999 : (duration * 0.034) / 2;
}
