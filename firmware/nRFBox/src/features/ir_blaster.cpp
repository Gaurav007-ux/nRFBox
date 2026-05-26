/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"
#include "../core/icon.h"

namespace IrBlaster {

  bool irActive = false;
  unsigned long lastButtonPress = 0;
  const unsigned long debounceTime = 300;
  unsigned long lastBlastTime = 0;
  const unsigned long blastInterval = 50;

  // Common IR power-off codes (NEC protocol)
  // Format: {frequency_kHz, header_mark, header_space, bit_mark, one_space, zero_space, num_bits, code}
  struct IRCode {
    const char* name;
    uint32_t code;
    uint8_t bits;
  };

  const IRCode irCodes[] = {
    {"Samsung TV",   0xE0E040BF, 32},
    {"LG TV",        0x20DF10EF, 32},
    {"Sony TV",      0xA90, 12},
    {"Panasonic",    0x400401FC, 32},
    {"Toshiba",      0x02FD48B7, 32},
    {"Philips",      0x0C, 12},
    {"Sharp",        0x2194, 15},
    {"Vizio",        0x20DF10EF, 32},
    {"TCL/RCA",      0x40BF00FF, 32},
    {"Universal 1",  0x00FF00FF, 32},
    {"Universal 2",  0x807F00FF, 32},
  };
  const int irCodeCount = sizeof(irCodes) / sizeof(irCodes[0]);
  int currentCodeIndex = 0;

  // Send a 38kHz IR pulse for a given duration in microseconds
  void irCarrier(unsigned int duration) {
    unsigned long startTime = micros();
    while (micros() - startTime < duration) {
      digitalWrite(IR_BLASTER_PIN, HIGH);
      delayMicroseconds(13);  // ~38kHz carrier (26us period / 2)
      digitalWrite(IR_BLASTER_PIN, LOW);
      delayMicroseconds(13);
    }
  }

  // Send NEC protocol IR code
  void sendNEC(uint32_t code, uint8_t bits) {
    // NEC Header: 9000us mark, 4500us space
    irCarrier(9000);
    delayMicroseconds(4500);

    // Send bits MSB first
    for (int i = bits - 1; i >= 0; i--) {
      irCarrier(560);  // Bit mark
      if (code & (1UL << i)) {
        delayMicroseconds(1690);  // '1' space
      } else {
        delayMicroseconds(560);   // '0' space
      }
    }

    // End mark
    irCarrier(560);
    delayMicroseconds(560);
  }

  // Send Sony SIRC protocol
  void sendSony(uint32_t code, uint8_t bits) {
    // Sony Header: 2400us mark, 600us space
    irCarrier(2400);
    delayMicroseconds(600);

    for (int i = bits - 1; i >= 0; i--) {
      if (code & (1UL << i)) {
        irCarrier(1200);  // '1' mark
      } else {
        irCarrier(600);   // '0' mark
      }
      delayMicroseconds(600);  // Space between bits
    }
  }

  void sendIRCode(int index) {
    IRCode ir = irCodes[index];
    if (ir.bits == 12 || ir.bits == 15) {
      // Sony SIRC protocol (12 or 15 bit)
      for (int repeat = 0; repeat < 3; repeat++) {
        sendSony(ir.code, ir.bits);
        delay(25);
      }
    } else {
      // NEC protocol (32 bit)
      sendNEC(ir.code, ir.bits);
    }
  }

  void updateDisplay() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Title bar
    display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(28, 1);
    display.print("IR BLASTER");
    display.setTextColor(SSD1306_WHITE);

    // Status
    display.setCursor(0, 14);
    display.print("Status: ");
    display.print(irActive ? "ACTIVE" : "STANDBY");

    // Current code
    display.setCursor(0, 26);
    display.print("Target:");
    display.setCursor(0, 36);
    display.print("> ");
    display.print(irCodes[currentCodeIndex].name);

    // Navigation hints
    display.drawFastHLine(0, 48, 128, SSD1306_WHITE);
    display.setCursor(0, 52);
    display.print("UP:On/Off L/R:Select");
    display.setCursor(0, 56);
    display.print("SEL:Exit");

    // Active indicator
    if (irActive) {
      display.fillCircle(120, 15, 3, SSD1306_WHITE);
    } else {
      display.drawCircle(120, 15, 3, SSD1306_WHITE);
    }

    display.display();
  }

  void irBlasterSetup() {
    Serial.begin(115200);
    pinMode(IR_BLASTER_PIN, OUTPUT);
    digitalWrite(IR_BLASTER_PIN, LOW);

    pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
    pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
    pinMode(BTN_PIN_RIGHT, INPUT_PULLUP);
    pinMode(BTN_PIN_LEFT, INPUT_PULLUP);

    irActive = false;
    currentCodeIndex = 0;
    
    updateDisplay();
    Serial.println("IR Blaster mode entered");
  }

  void irBlasterLoop() {
    unsigned long currentMillis = millis();

    // UP button: Toggle IR blasting on/off
    if (digitalRead(BUTTON_UP_PIN) == LOW && currentMillis - lastButtonPress > debounceTime) {
      irActive = !irActive;
      lastButtonPress = currentMillis;
      Serial.print("IR Blaster: ");
      Serial.println(irActive ? "ON" : "OFF");
      
      if (irActive) {
        setLedColour("red");
      } else {
        setLedColour("0");
        digitalWrite(IR_BLASTER_PIN, LOW);
      }
      
      updateDisplay();
      while (digitalRead(BUTTON_UP_PIN) == LOW);  // Wait for release
    }

    // RIGHT button: Next IR code
    if (digitalRead(BTN_PIN_RIGHT) == LOW && currentMillis - lastButtonPress > debounceTime) {
      currentCodeIndex = (currentCodeIndex + 1) % irCodeCount;
      lastButtonPress = currentMillis;
      Serial.print("IR Code: ");
      Serial.println(irCodes[currentCodeIndex].name);
      updateDisplay();
      while (digitalRead(BTN_PIN_RIGHT) == LOW);
    }

    // LEFT button: Previous IR code
    if (digitalRead(BTN_PIN_LEFT) == LOW && currentMillis - lastButtonPress > debounceTime) {
      currentCodeIndex = (currentCodeIndex - 1 + irCodeCount) % irCodeCount;
      lastButtonPress = currentMillis;
      Serial.print("IR Code: ");
      Serial.println(irCodes[currentCodeIndex].name);
      updateDisplay();
      while (digitalRead(BTN_PIN_LEFT) == LOW);
    }

    // DOWN button: Blast all codes sequentially (TV-B-Gone style)
    if (digitalRead(BUTTON_DOWN_PIN) == LOW && currentMillis - lastButtonPress > debounceTime) {
      lastButtonPress = currentMillis;
      setLedColour("yellow");
      
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(15, 10);
      display.print("BLASTING ALL");
      display.setCursor(15, 25);
      display.print("CODES...");
      display.display();

      for (int i = 0; i < irCodeCount; i++) {
        // Check if select pressed to abort
        if (digitalRead(BUTTON_SELECT_PIN) == LOW) break;
        
        display.fillRect(0, 40, 128, 24, SSD1306_BLACK);
        display.setCursor(0, 42);
        display.print(i + 1);
        display.print("/");
        display.print(irCodeCount);
        display.print(": ");
        display.print(irCodes[i].name);
        
        // Progress bar
        int progress = map(i, 0, irCodeCount - 1, 0, 120);
        display.drawRect(4, 55, 120, 6, SSD1306_WHITE);
        display.fillRect(4, 55, progress, 6, SSD1306_WHITE);
        display.display();

        sendIRCode(i);
        delay(100);
      }
      
      setLedColour(irActive ? "red" : "0");
      updateDisplay();
      while (digitalRead(BUTTON_DOWN_PIN) == LOW);
    }

    // If active, continuously blast the selected IR code
    if (irActive && currentMillis - lastBlastTime > blastInterval) {
      sendIRCode(currentCodeIndex);
      lastBlastTime = currentMillis;
      
      // Blink green LED while transmitting
      static bool ledState = false;
      ledState = !ledState;
      if (ledState) {
        setLedColour("red");
      } else {
        setLedColour("green");
      }
    }
  }
}
