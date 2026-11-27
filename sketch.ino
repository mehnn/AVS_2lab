// Arduino UNO + keypad 4x4 + servo + buzzer + manual button
// Original idea: https://wokwi.com/projects/432305683097729025
// Modification: 15-second lockout after three wrong PIN codes.

#include <Keypad.h>
#include <Servo.h>
#include <string.h>

const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

const byte SERVO_PIN = 12;
const byte BUZZER_PIN = 13;
const byte BUTTON_PIN = 10;
const char CORRECT_PIN[] = "1203";
const byte PIN_LENGTH = 4;
const byte MAX_ERRORS = 3;
const unsigned long LOCKOUT_TIME_MS = 15000UL;
const unsigned long BUTTON_DELAY_MS = 50UL;

Servo lockServo;
char enteredPin[PIN_LENGTH + 1] = {0};
byte enteredLength = 0;
byte failedAttempts = 0;
bool doorOpened = false;
bool blocked = false;
unsigned long blockStartedAt = 0;
bool buttonPressedBefore = false;
unsigned long lastButtonAction = 0;

void clearPin() {
  enteredLength = 0;
  enteredPin[0] = '\0';
}

void setDoor(bool shouldOpen) {
  doorOpened = shouldOpen;
  lockServo.write(shouldOpen ? 90 : 0);
  Serial.println(shouldOpen ? "DOOR: OPEN" : "DOOR: CLOSED");
}

void startBlocking(unsigned long now) {
  blocked = true;
  blockStartedAt = now;
  clearPin();
  setDoor(false);
  tone(BUZZER_PIN, 450, 700);
  Serial.println("LOCKOUT: 15 seconds. Keypad and button disabled.");
}

void handleKey(char key, unsigned long now) {
  if (blocked) {
    Serial.println("LOCKOUT: wait...");
    return;
  }

  // After successful login, '*' closes the door again.
  if (doorOpened) {
    if (key == '*') {
      setDoor(false);
    } else {
      Serial.println("Press * to close the door.");
    }
    return;
  }

  if (key == '*') {
    clearPin();
    Serial.println("PIN input cleared.");
    return;
  }

  // Only numeric keys count as password symbols.
  if (key < '0' || key > '9') {
    return;
  }

  enteredPin[enteredLength++] = key;
  enteredPin[enteredLength] = '\0';
  Serial.print("PIN entered: ");
  for (byte i = 0; i < enteredLength; i++) Serial.print('*');
  Serial.println();

  // Four digits are checked automatically; no need to press '#'.
  if (enteredLength == PIN_LENGTH) {
    if (strcmp(enteredPin, CORRECT_PIN) == 0) {
      failedAttempts = 0;
      setDoor(true);
      tone(BUZZER_PIN, 1200, 150);
      Serial.println("ACCESS GRANTED");
    } else {
      failedAttempts++;
      tone(BUZZER_PIN, 450, 300);
      Serial.print("WRONG PIN. Failed attempts: ");
      Serial.println(failedAttempts);
      if (failedAttempts >= MAX_ERRORS) {
        startBlocking(now);
      }
    }
    clearPin();
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  lockServo.attach(SERVO_PIN);
  setDoor(false);
  Serial.println("Electronic lock ready. Enter 4 digits.");
  Serial.println("Correct PIN for demo: 1203. * = clear/close.");
  Serial.println("3 errors -> 15 second lockout.");
}

void loop() {
  unsigned long now = millis();

  // Unsigned arithmetic works even if millis() wraps around.
  if (blocked && (now - blockStartedAt >= LOCKOUT_TIME_MS)) {
    blocked = false;
    failedAttempts = 0;
    clearPin();
    Serial.println("LOCKOUT ENDED. Try again.");
  }

  char key = keypad.getKey();
  if (key) handleKey(key, now);

  // Manual button, as in the source project. It cannot bypass lockout.
  bool buttonNow = (digitalRead(BUTTON_PIN) == LOW);
  if (buttonNow && !buttonPressedBefore &&
      (now - lastButtonAction >= BUTTON_DELAY_MS)) {
    if (blocked) {
      Serial.println("LOCKOUT: manual button is disabled.");
    } else {
      setDoor(!doorOpened);
    }
    lastButtonAction = now;
  }
  buttonPressedBefore = buttonNow;
}
