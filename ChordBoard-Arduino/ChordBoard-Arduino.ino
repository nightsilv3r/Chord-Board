#include <Keyboard.h>

// RGB LED Pins (15 = Red, 14 = Green, 16 = Blue)
const int redPin   = 15;
const int greenPin = 14;
const int bluePin  = 16;
const bool isCommonAnode = false; 

// Software brightness: 1 (very dim) to 100 (full brightness)
const int ledBrightness = 5;

// Button pin array:
// Index 0..3 = B1..B4 (Values 1, 2, 4, 8)
// Index 4    = Act 1  (Pin 7 -> 1x Shift, 2x+hold Backspace, 3x Cancel)
// Index 5    = Act 2  (Pin 8 -> Cycle Mode)
// Index 6    = B5     (Pin 5 -> Value 16)
const int numButtons = 7;
const int buttonPins[numButtons] = {3, 2, 6, 4, 7, 8, 5};

enum Mode {
  MODE_LETTERS = 0,   // Red LED
  MODE_NUMBERS = 1,   // Blue LED
  MODE_SHORTCUTS = 2  // Green LED
};
Mode currentMode = MODE_LETTERS;

// Target LED color state
bool targetR = false, targetG = false, targetB = false;

// German QWERTZ mapping (US HID scan codes translated for DE layout)
const char letterChords[32] = {
  0,
  'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', // 1 - 8
  'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', // 9 - 16
  'q', 'r', 's', 't', 'u', 'v', 'w', 'x', // 17 - 24
  'z', 'y', ' ', '.', ',', '|', '\n'     // 25 - 31
};

const char numberChords[32] = {
  0,
  '1', '2', '3', '4', '5', '6', '7', '8', // 1 - 8
  '9', '0', '/', ')', '*', '(', '<', '&', // 9 - 16
  '!', '@', '\\','$', '%', '^', '}', ']', // 17 - 24
  '?', '_', '>', 0,   ';', '=', ':'       // 25 - 31
};

uint8_t activeChord = 0;
bool chordInProgress = false;

// Multi-tap Shift & Repeating Backspace state (Act 1)
bool shiftArmed = false;
int shiftTapCount = 0;
unsigned long lastShiftTapTime = 0;
const unsigned long multiTapWindow = 350;

bool backspaceRepeating = false;
unsigned long lastBackspaceTime = 0;
const unsigned long backspaceHoldDelay = 300;
const unsigned long backspaceRepeatRate = 60;

bool lastState[numButtons];
unsigned long lastDebounce[numButtons];
const unsigned long debounceMs = 15;

void setup() {
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  for (int i = 0; i < numButtons; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    lastState[i] = HIGH;
    lastDebounce[i] = 0;
  }

  updateModeLED();
  Keyboard.begin();
}

void loop() {
  refreshLED(); // Continuously pulse LED at ledBrightness %

  unsigned long now = millis();
  bool anySignHeld = false;

  if (shiftTapCount > 0 && !backspaceRepeating && (now - lastShiftTapTime > multiTapWindow)) {
    shiftTapCount = 0;
  }

  for (int i = 0; i < numButtons; i++) {
    bool reading = digitalRead(buttonPins[i]);

    if (reading != lastState[i] && (now - lastDebounce[i]) > debounceMs) {
      lastDebounce[i] = now;
      lastState[i] = reading;

      // Act 2 (index 5, Pin 8): Toggle Mode
      if (i == 5 && reading == LOW) {
        currentMode = (Mode)((currentMode + 1) % 3);
        updateModeLED();
      }

      // Act 1 (index 4, Pin 7): 1st tap = Shift, 2nd tap (+ hold) = Backspace, 3rd tap = Cancel
      if (i == 4) {
        if (reading == LOW) {
          shiftTapCount++;
          lastShiftTapTime = now;

          if (shiftTapCount == 1) {
            shiftArmed = true;
          } else if (shiftTapCount == 2) {
            shiftArmed = false;
            backspaceRepeating = true;
            lastBackspaceTime = now + (backspaceHoldDelay - backspaceRepeatRate);
            Keyboard.write(KEY_BACKSPACE);
          } else {
            shiftArmed = false;
            backspaceRepeating = false;
            shiftTapCount = 0;
          }
          updateModeLED();
        } else {
          backspaceRepeating = false;
        }
      }
    }

    // Accumulate the 5 sign buttons (B1..B5) while held down
    if (lastState[i] == LOW) {
      if (i == 0) { activeChord |= (1 << 0); anySignHeld = true; } // B1 (Pin 3) = 1
      if (i == 1) { activeChord |= (1 << 1); anySignHeld = true; } // B2 (Pin 2) = 2
      if (i == 2) { activeChord |= (1 << 2); anySignHeld = true; } // B3 (Pin 6) = 4
      if (i == 3) { activeChord |= (1 << 3); anySignHeld = true; } // B4 (Pin 4) = 8
      if (i == 6) { activeChord |= (1 << 4); anySignHeld = true; } // B5 (Pin 5) = 16
    }
  }

  if (backspaceRepeating && lastState[4] == LOW) {
    if (now >= lastBackspaceTime && (now - lastBackspaceTime >= backspaceRepeatRate)) {
      lastBackspaceTime = now;
      Keyboard.write(KEY_BACKSPACE);
    }
  }

  if (anySignHeld) {
    chordInProgress = true;
  } else if (chordInProgress) {
    sendChord(activeChord);
    activeChord = 0;
    chordInProgress = false;
  }
}

void sendChord(uint8_t chord) {
  if (chord == 0 || chord > 31) return;

  if (currentMode == MODE_LETTERS) {
    if (shiftArmed) Keyboard.press(KEY_LEFT_SHIFT);
    char c = letterChords[chord];
    if (c != 0) Keyboard.write(c);
    if (shiftArmed) Keyboard.release(KEY_LEFT_SHIFT);
  } 
  else if (currentMode == MODE_NUMBERS) {
    if (chord == 28) {
      Keyboard.press(KEY_RIGHT_ALT);
      Keyboard.press('q');
      delay(10);
      Keyboard.releaseAll();
    } else {
      if (shiftArmed) Keyboard.press(KEY_LEFT_SHIFT);
      char c = numberChords[chord];
      if (c != 0) Keyboard.write(c);
      if (shiftArmed) Keyboard.release(KEY_LEFT_SHIFT);
    }
  } 
  else if (currentMode == MODE_SHORTCUTS) {
    if (shiftArmed) Keyboard.press(KEY_LEFT_SHIFT);
    switch (chord) {
      case 1:  sendShortcut('c'); break; // Copy  (Ctrl+C)
      case 2:  sendShortcut('v'); break; // Paste (Ctrl+V)
      case 3:  sendShortcut('x'); break; // Cut   (Ctrl+X)
      case 4:  sendShortcut('y'); break; // Undo  (Ctrl+Z on DE layout)
      case 5:  sendShortcut('z'); break; // Redo  (Ctrl+Y on DE layout)
      case 6:  sendShortcut('a'); break; // Select All
      case 7:  sendShortcut('s'); break; // Save
      case 8:  sendShortcut('f'); break; // Find
      case 9:  sendShortcut('w'); break; // Close Tab
      case 10: sendShortcut('t'); break; // New Tab
    }
    if (shiftArmed) Keyboard.release(KEY_LEFT_SHIFT);
  }

  if (shiftArmed) {
    shiftArmed = false;
    shiftTapCount = 0;
    updateModeLED();
  }
}

void sendShortcut(char key) {
  Keyboard.press(KEY_LEFT_CTRL);
  Keyboard.press(key);
  delay(10);
  Keyboard.release(key);
  Keyboard.release(KEY_LEFT_CTRL);
}

void updateModeLED() {
  if (shiftArmed) {
    setLED(true, true, true); // White = Shift armed
    return;
  }

  if (currentMode == MODE_LETTERS) {
    setLED(true, false, false);  // Red = Letters
  } else if (currentMode == MODE_NUMBERS) {
    setLED(false, false, true);  // Blue = Numbers & Symbols
  } else {
    setLED(false, true, false);  // Green = Shortcuts
  }
}

void setLED(bool r, bool g, bool b) {
  targetR = r;
  targetG = g;
  targetB = b;
}

void refreshLED() {
  // 1000us (1kHz) software PWM cycle
  unsigned int phase = micros() % 1000;
  bool onPhase = phase < (unsigned int)(ledBrightness * 10);

  bool r = targetR && onPhase;
  bool g = targetG && onPhase;
  bool b = targetB && onPhase;

  if (isCommonAnode) {
    r = !r;
    g = !g;
    b = !b;
  }

  digitalWrite(redPin, r ? HIGH : LOW);
  digitalWrite(greenPin, g ? HIGH : LOW);
  digitalWrite(bluePin, b ? HIGH : LOW);
}