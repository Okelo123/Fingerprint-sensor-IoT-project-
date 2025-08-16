// ===== Smart Lock with Fingerprint + Blynk Notifications =====
// Hardware: ESP32, R503 Fingerprint Sensor, Relay Module, 12V Solenoid Lock
// Blynk IoT Platform for Remote Monitoring and Alerts

// ========== BLYNK CONFIGURATION ==========
#define BLYNK_TEMPLATE_ID "TMPL50-gr9L1X"
#define BLYNK_TEMPLATE_NAME "SmartLock"
#define BLYNK_AUTH_TOKEN "u4Sl0bwsRP5J0jFqeBDKgxoHVtqGFRaB"

#include <Adafruit_Fingerprint.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <TimeLib.h>



char ssid[] = "GUEST";
char pass[] = "Zu@1997!";

// ========== PIN DEFINITIONS ==========
#define RELAY_PIN 25
#define STATUS_PIN V0  // Blynk virtual pin for lock status

// ========== FINGERPRINT SETUP ==========
HardwareSerial mySerial(2); // RX: GPIO16, TX: GPIO17
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

void setup() {
  Serial.begin(115200);
  mySerial.begin(57600);
  
  finger.begin(57600);
  if (finger.verifyPassword()) {
    Serial.println("[OK] Fingerprint sensor detected.");
  } else {
    Serial.println("[ERROR] Fingerprint sensor not found.");
    while (1);
  }

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Lock is initially locked

  WiFi.begin(ssid, pass);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  Blynk.virtualWrite(STATUS_PIN, "Locked");
}

void loop() {
  Blynk.run();
  getFingerprintID();
}

// ========== UNLOCK FUNCTION ==========
void unlockLock() {
  digitalWrite(RELAY_PIN, HIGH);  // Unlock the lock
  Blynk.virtualWrite(STATUS_PIN, "Unlocked");

  // Notify unlock event
  String unlockTime = String(hour()) + ":" + String(minute());
  Blynk.logEvent("lock_unlocked", "Lock opened at: " + unlockTime);

  delay(5000);  // Hold unlocked for 5 seconds

  digitalWrite(RELAY_PIN, LOW);   // Re-lock the lock
  Blynk.virtualWrite(STATUS_PIN, "Locked");

  // Notify lock event
  String lockTime = String(hour()) + ":" + String(minute());
  Blynk.logEvent("lock_locked", "Lock closed at: " + lockTime);
}

// ========== FINGERPRINT VERIFICATION ==========
uint8_t getFingerprintID() {
  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK) return p;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return p;

  p = finger.fingerSearch();
  if (p == FINGERPRINT_OK) {
    Serial.println("[ACCESS GRANTED] Finger matched.");
    unlockLock();
  } else {
    Serial.println("[ACCESS DENIED] No match found.");
  }

  return p;
}
