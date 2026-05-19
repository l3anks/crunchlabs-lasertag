#pragma region LICENSE
/*
  ************************************************************************************
  * MIT License
  *
  * Copyright (c) 2025 Crunchlabs LLC (Laser Tag: Stock Code)

  * Permission is hereby granted, free of charge, to any person obtaining a copy
  * of this software and associated documentation files (the "Software"), to
  deal
  * in the Software without restriction, including without limitation the rights
  * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  * copies of the Software, and to permit persons to whom the Software is
  furnished
  * to do so, subject to the following conditions:
  *
  * The above copyright notice and this permission notice shall be included in
  all
  * copies or substantial portions of the Software.
  *
  * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED,
  * INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR
  A
  * PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
  COPYRIGHT
  * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
  ACTION OF
  * CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
  SOFTWARE
  * OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
  *
  ************************************************************************************
*/
#pragma endregion LICENSE

#pragma region PIN_DEFINITIONS
// >>>>>>>>>>>>>>>>>>>>>>>>>>>> PIN DEFINITIONS <<<<<<<<<<<<<<<<<<<<<<<<<<<<
#define IR_SEND_PIN 3
#define IR_RECEIVE_PIN 5
#define _IR_TIMING_TEST_PIN 7

#define SERVO_PIN 9
#define TRIGGER_PIN 12

#define TEAM1_PIN 15 // A1 pin
#define TEAM2_PIN 16 // A2 pin
#define TEAM3_PIN 17 // A3 pin
#define MOTOR_PIN 10
#define LED_PIN 11
#define LED_COUNT 6
#pragma endregion PIN_DEFINITIONS

//////////////////////////////////////////////////
//  LIBRARIES  //
//////////////////////////////////////////////////
#pragma region LIBRARIES
#define DECODE_NEC // defines IR Protocol (Apple and Onkyo)

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <IRremote.hpp>
#include <Servo.h>

Servo myservo;
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

#pragma endregion LIBRARIES

#pragma region GAME_PARAMETERS
// >>>>>>>>>>>>>>>>>>>>>>>>>>> GAME PARAMETERS <<<<<<<<<<<<<<<<<<<<<<<<<<<<<
#define DEBOUNCE_DELAY 20

#define SERVO_INITIAL_POS 150 // how agressively to undarken goggles
#define SERVO_READY_POS 120   // reduce aggresiveness near end of action
#define SERVO_HIT_POS 52

#define TRIGGER_COOLDOWN 500 // milliseconds
#define HIT_TIMEOUT 8000     // milliseconds

int team = 1; // default

// >>>>>>>>>>>>>>>>>>>>>>>>>>> GAME VARIABLES <<<<<<<<<<<<<<<<<<<<<<<<<<<<<<

int lastTriggerVal = 1;                  // trigger debounce variable
unsigned long lastTDebounceTime = 0;     // trigger button debounce time
int triggerState;                        // trigger debounce result
bool buttonWasReleased = true;           // release check, no "full auto"
unsigned long previousTriggerMillis = 0; // cooldown timestamp between shots

// Initialize game timeout variable
unsigned long timeoutStartTime = -HIT_TIMEOUT - 1000;

// IR pulse, tracks team distinction
uint8_t sCommand;    // IR command being sent
uint8_t rcvCommand1; // IR command being recieved
uint8_t rcvCommand2; // IR command being recieved

// Ammo and Reload Variables
int ammoCount = LED_COUNT; // Current ammo count
unsigned long triggerPressStartTime =
    0;                          // Timestamp for when trigger was pressed
bool isPressingTrigger = false; // Tracks trigger state for reload timing
#define RELOAD_TIME 1500        // 1.5 seconds for reload

// Lives Variable
int livesCount = 5; // 5 lives per player
#pragma endregion GAME_PARAMETERS

//////////////////////////////////////////////////
//  S E T U P //
//////////////////////////////////////////////////
#pragma region SETUP
void setup() {

  // Move Goggles to start config
  myservo.attach(SERVO_PIN);
  myservo.write(SERVO_INITIAL_POS);
  delay(500);
  myservo.write(SERVO_READY_POS);
  delay(500);
  myservo.detach();

  pinMode(TRIGGER_PIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(TEAM1_PIN, INPUT_PULLUP);
  pinMode(TEAM2_PIN, INPUT_PULLUP);
  pinMode(TEAM3_PIN, INPUT_PULLUP);
  pinMode(MOTOR_PIN, OUTPUT);
  digitalWrite(MOTOR_PIN, LOW); // Set to 0V (OFF) by default

  if (digitalRead(TEAM1_PIN) == LOW) {
    team = 1;
  } else if (digitalRead(TEAM2_PIN) == LOW) {
    team = 2;
  } else if (digitalRead(TEAM3_PIN) == LOW) {
    team = 3;
  }

  if (team == 1) {
    sCommand = 0x34;
    rcvCommand1 = 0x35;
    rcvCommand2 = 0x36;
  } else if (team == 2) {
    sCommand = 0x35;
    rcvCommand1 = 0x34;
    rcvCommand2 = 0x36;
  } else {
    sCommand = 0x36;
    rcvCommand1 = 0x34;
    rcvCommand2 = 0x35;
  }

  Serial.begin(115200);
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);

  strip.begin();
  strip.setBrightness(50); // Set brightness to ~20%
  updateAmmoLEDs();
  strip.show();
}
#pragma endregion SETUP

//////////////////////////////////////////////////
//  L O O P //
//////////////////////////////////////////////////
#pragma region LOOP
void loop() {
  unsigned long currentMillis = millis();

  handleTrigger(currentMillis);
  handleIRReception();
  checkReload(currentMillis);
}
#pragma endregion LOOP

//////////////////////////////////////////////////
//  GAMEPLAY FUNCTIONS  //
//////////////////////////////////////////////////
#pragma region GAMEPLAY_FUNCTIONS

// Read Trigger ----------
void handleTrigger(unsigned long currentMillis) {
  bool triggerPressed = ReadTriggerButton();

  if (triggerPressed && buttonWasReleased &&
      currentMillis - previousTriggerMillis >= TRIGGER_COOLDOWN) {
    if (ammoCount > 0) {
      previousTriggerMillis = currentMillis;
      buttonWasReleased = false;
      ammoCount--;
      updateAmmoLEDs();
      sendIR_Pulse();
    }

    // Start tracking for reload if button just pressed
    if (!isPressingTrigger) {
      triggerPressStartTime = currentMillis;
      isPressingTrigger = true;
    }
  } else if (!triggerPressed) {
    buttonWasReleased = true;
    isPressingTrigger = false;
  }
}

// Check for reload hold ----------
void checkReload(unsigned long currentMillis) {
  if (isPressingTrigger &&
      (currentMillis - triggerPressStartTime >= RELOAD_TIME)) {
    if (ammoCount < LED_COUNT) {
      ammoCount = LED_COUNT;
      updateAmmoLEDs();
      // Visual feedback for reload could be added here (e.g. a quick flash)
      Serial.println("Reloaded!");
    }
  }
}

// Update LED strip based on ammo ----------
void updateAmmoLEDs() {
  for (int i = 0; i < LED_COUNT; i++) {
    if (i < ammoCount) {
      strip.setPixelColor(i, strip.Color(0, 255, 0)); // Green for ammo
    } else {
      strip.setPixelColor(i, strip.Color(0, 0, 0)); // Off
    }
  }
  strip.show();
}

// Fire "Shot" ----------
void sendIR_Pulse() {
  Serial.flush();
  IrSender.sendNEC(0x00, sCommand, 3);
  delay(10);
}

// Read incoming message ----------
void handleIRReception() {
  if (IrReceiver.decode()) {
    checkPlayerHit();
    IrReceiver.resume(); // Ensure IR receiver is reset
  }
}

// Check if message is a "shot" from an enemy team ----------
void checkPlayerHit() {
  if (IrReceiver.decodedIRData.command == rcvCommand1 ||
      IrReceiver.decodedIRData.command == rcvCommand2) {
    if (millis() - timeoutStartTime > HIT_TIMEOUT + 1000) {
      markHit();
    }
  }
}

// Move goggles if hit ----------
void markHit() {
  if (livesCount <= 0)
    return;
  livesCount--;

  // get current time
  timeoutStartTime = millis();

  // move goggles to darken
  myservo.attach(SERVO_PIN);
  myservo.write(SERVO_HIT_POS);

  // Calculate rumble pattern based on lives lost
  int lostLives = 5 - livesCount; // Ranges from 1 to 5
  int pauseDuration = 600;        // 600ms gap between rumbles
  if (lostLives == 1) {
    pauseDuration = 0; // No pause if only 1 rumble
  }

  // Total playtime allocated over HIT_TIMEOUT (8000ms)
  // Rumble duration calculated to span exactly the 8 seconds
  int rumbleDuration =
      (HIT_TIMEOUT - ((lostLives - 1) * pauseDuration)) / lostLives;

  for (int i = 0; i < lostLives; i++) {
    digitalWrite(MOTOR_PIN, HIGH); // Motor ON (Sends 5V)
    delay(rumbleDuration);
    digitalWrite(MOTOR_PIN, LOW); // Motor OFF (Drops to 0V)

    if (i < lostLives - 1) {
      delay(pauseDuration);
    }
  }

  if (livesCount == 0) {
    // When all 5 lives are gone, close the goggles permanently until the board
    // is rebooted
    while (true) {
      delay(100);
    }
  }

  while (millis() - timeoutStartTime < HIT_TIMEOUT) {
    // Ensure the 8 seconds (HIT_TIMEOUT) are up
    delay(10);
  }

  // and then open
  myservo.write(SERVO_INITIAL_POS);
  delay(500);
  myservo.write(SERVO_READY_POS);
  delay(500);
  myservo.detach();
}
#pragma endregion GAMEPLAY_FUNCTIONS

#pragma region BUTTON_DEBOUNCING
bool ReadTriggerButton() {
  int triggerVal = digitalRead(TRIGGER_PIN);
  if (triggerVal != lastTriggerVal) {
    lastTDebounceTime = millis();
  }
  if ((millis() - lastTDebounceTime) > DEBOUNCE_DELAY) {
    if (triggerVal != triggerState) {
      triggerState = triggerVal;
    }
  }
  lastTriggerVal = triggerVal;
  return triggerState == LOW;
}
#pragma endregion BUTTON_DEBOUNCING
