#include <Adafruit_Fingerprint.h>
#include <SoftwareSerial.h>

#define RELAY_PIN 7
#define FP_RX 2
#define FP_TX 3

SoftwareSerial fingerSerial(FP_RX, FP_TX);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fingerSerial);

int pendingEnrollID = 0;

void setup() {
  Serial.begin(9600); // Bluetooth serial
  finger.begin(57600);

  pinMode(RELAY_PIN, OUTPUT);
  lockDoor();

  Serial.println("=== Smart Lock ===");
  Serial.println("U = Unlock, L = Lock, E = Enroll fingerprint");

  if (finger.verifyPassword()) {
    Serial.println("✅ AS608 Fingerprint sensor found!");
  } else {
    Serial.println("❌ Fingerprint sensor not detected!");
    while (1);
  }
}

void loop() {
  handleBluetooth();
  checkFingerprint();
}

// ================= Bluetooth Commands =================
void handleBluetooth() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd.equalsIgnoreCase("U")) {
      unlockDoor();
      Serial.println("🔓 Door unlocked via Bluetooth");
    }
    else if (cmd.equalsIgnoreCase("L")) {
      lockDoor();
      Serial.println("🔒 Door locked via Bluetooth");
    }
    else if (cmd.equalsIgnoreCase("E")) {
      Serial.println("📌 Enter Finger ID (1-127):");
      while (!Serial.available());
      pendingEnrollID = Serial.parseInt();
      if (pendingEnrollID >= 1 && pendingEnrollID <= 127) {
        enrollFingerprint(pendingEnrollID);
        Serial.println("📱 Type U to unlock or L to lock");
      } else {
        Serial.println("⚠ Invalid ID. Try again.");
      }
    }
  }
}

// ================= Fingerprint Unlock =================
void checkFingerprint() {
  uint8_t p = finger.getImage();
  if (p == FINGERPRINT_NOFINGER) return;
  if (p != FINGERPRINT_OK) return;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return;

  p = finger.fingerFastSearch();
  if (p == FINGERPRINT_OK) {
    Serial.print("✅ Match found! ID #");
    Serial.println(finger.fingerID);
    unlockDoorAuto();
  } else {
    Serial.println("❌ No match");
  }
}

// ================= Enroll Fingerprint =================
void enrollFingerprint(int id) {
  int p = -1;

  // First scan
  Serial.print("📷 Place finger for ID #");
  Serial.println(id);
  waitForFinger();
  countdownScan(1);

  p = finger.getImage();
  if (p != FINGERPRINT_OK) { Serial.println("⚠ Failed to capture first image"); return; }
  if (finger.image2Tz(1) != FINGERPRINT_OK) { Serial.println("⚠ Failed to convert first image"); return; }

  Serial.println("✅ First scan complete. Remove finger");
  waitForFingerRemoval();

  // Second scan
  Serial.println("📷 Place same finger again");
  waitForFinger();
  countdownScan(2);

  p = finger.getImage();
  if (p != FINGERPRINT_OK) { Serial.println("⚠ Failed to capture second image"); return; }
  if (finger.image2Tz(2) != FINGERPRINT_OK) { Serial.println("⚠ Failed to convert second image"); return; }

  // Create and store
  if (finger.createModel() == FINGERPRINT_OK) {
    if (finger.storeModel(id) == FINGERPRINT_OK) {
      Serial.println("🎯 Fingerprint stored successfully!");
    } else {
      Serial.println("⚠ Storage error");
    }
  } else {
    Serial.println("⚠ Fingerprints did not match. Try again.");
  }
}

// ================= Helpers =================
void waitForFinger() {
  while (finger.getImage() != FINGERPRINT_OK);
}

void waitForFingerRemoval() {
  while (finger.getImage() != FINGERPRINT_NOFINGER);
}

void countdownScan(int scanNumber) {
  Serial.print("⏳ Scanning ");
  Serial.print(scanNumber);
  Serial.println("...");

  for (int i = 3; i > 0; i--) {
    Serial.print(i);
    Serial.print("... ");
    delay(1000);
  }
  Serial.println();
}

// ================= Door Control =================
void unlockDoorAuto() {
  digitalWrite(RELAY_PIN, HIGH); // Unlock
  Serial.println("🔓 Door unlocked by fingerprint");
  delay(5000); // Keep unlocked for 5 seconds
  lockDoor();
  Serial.println("🔒 Door locked automatically");
}

void unlockDoor() {
  digitalWrite(RELAY_PIN, HIGH);
}

void lockDoor() {
  digitalWrite(RELAY_PIN, LOW);
}
