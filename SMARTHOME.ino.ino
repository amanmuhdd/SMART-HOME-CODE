#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <Keypad.h>

// ---------------- RFID SETUP ---------------- //
#define SS_PIN 10
#define RST_PIN 9
MFRC522 rfid(SS_PIN, RST_PIN);
byte validUID[4] = {0xF3, 0xD6, 0xDA, 0x2A};

// ---------------- LCD ---------------- //
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- SERVOS ---------------- //
Servo doorServo;   // Door servo
Servo rainServo;   // Rain servo

// ---------------- KEYPAD ---------------- //
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'D','C','B','A'},
  {'#','9','6','3'},
  {'0','8','5','2'},
  {'*','7','4','1'}
};
byte rowPins[ROWS] = {2, 3, 4, 5};
byte colPins[COLS] = {6, 7, 8, 9};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);
String password = "1234";
String input = "";

// ---------------- COUNTERS ---------------- //
int doorOpenCount = 0;
int wrongPasswordCount = 0;

// ---------------- WATER SENSOR ---------------- //
#define WATER_SENSOR_PIN A1
bool rainDetected = false;

// ---------------- BUZZER ---------------- //
#define BUZZER_PIN 22   // Passive buzzer positive to pin 22, negative to GND

// Check UID
bool isUIDMatch(byte *uid) {
  for (byte i = 0; i < 4; i++) {
    if (uid[i] != validUID[i]) return false;
  }
  return true;
}

// Unlock function
void unlockDoor() {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Door Unlocked");
  doorServo.write(180);
  delay(3000);
  doorServo.write(0);

  doorOpenCount++;
  Serial.print("DOOR_OPEN:");
  Serial.println(doorOpenCount);

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Door Locked");
  delay(1500);
  lcd.clear();
}

// ---------------- RAIN FUNCTION ---------------- //
void checkRain() {
  int sensorValue = analogRead(WATER_SENSOR_PIN);

  if (sensorValue > 500 && !rainDetected) {
    rainDetected = true;
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Rain Detected!");
    rainServo.write(0);
    Serial.println("RAIN_DETECTED");
  }

  if (sensorValue <= 500 && rainDetected) {
    rainDetected = false;
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Rain Stopped");
    rainServo.write(90);
    Serial.println("RAIN_STOPPED");
    lcd.clear();
  }
}

void setup() {
  Serial.begin(9600);

  SPI.begin();
  rfid.PCD_Init();

  lcd.init();
  lcd.backlight();

  doorServo.attach(A3);
  doorServo.write(0);

  rainServo.attach(A2);
  rainServo.write(90);

  pinMode(WATER_SENSOR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  lcd.print(" Smart Door ");
  delay(1500);
  lcd.clear();
}

void loop() {
  // Check rain sensor
  checkRain();

  // Keypad access
  char key = keypad.getKey();
  if (key) {
    lcd.setCursor(0, 0);
    lcd.print("Enter Password:");
    if (key >= '0' && key <= '9') {
      input += key;
      lcd.setCursor(0, 1);
      lcd.print(input);
    }
    if (key == '#') {
      if (input == password) {
        unlockDoor();
      } else {
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Wrong Password");
        wrongPasswordCount++;
        Serial.print("WRONG_PASS:");
        Serial.println(wrongPasswordCount);

        // Passive buzzer buzz for 2 seconds
        tone(BUZZER_PIN, 1000, 2000);
        delay(2500);

        lcd.clear();
      }
      input = "";
    }
    if (key == '*') {
      input = "";
      lcd.clear();
    }
  }

  // RFID access
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Card Detected");
    if (isUIDMatch(rfid.uid.uidByte)) {
      unlockDoor();
    } else {
      lcd.setCursor(0,1);
      lcd.print("Access Denied");
      wrongPasswordCount++;
      Serial.print("WRONG_PASS:");
      Serial.println(wrongPasswordCount);

      // Passive buzzer buzz for 2 seconds
      tone(BUZZER_PIN, 1000, 2000);
      delay(2500);

      lcd.clear();
    }
  }
}