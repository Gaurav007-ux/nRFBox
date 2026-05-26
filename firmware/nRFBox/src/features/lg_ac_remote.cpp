/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"

// XBM format LSB-first
const unsigned char icon_temp_up[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0xc0, 0x03, 0xe0, 0x07, 0xf0, 0x0f, 0x80, 0x01, 
  0x80, 0x01, 0x80, 0x01, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

const unsigned char icon_temp_down[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x01, 
  0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

const unsigned char icon_exit[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x10, 0x1c, 0x38, 0x3e, 0x7c, 0x7f, 0xfe, 0x7f, 0xfe, 
  0x3e, 0x7c, 0x1c, 0x38, 0x08, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

const unsigned char icon_power_ac[] PROGMEM = {
  0x00, 0x00, 0x80, 0x01, 0x80, 0x01, 0xb0, 0x0d, 0xb8, 0x1d, 0x98, 0x19, 0x8c, 0x31, 0x0c, 0x30, 
  0x0c, 0x30, 0x0c, 0x30, 0x18, 0x18, 0x38, 0x1c, 0xf0, 0x0f, 0xc0, 0x03, 0x00, 0x00, 0x00, 0x00
};

namespace LgAcRemote {

  int acTemp = 24;
  bool acPower = false;
  unsigned long lastButtonPress = 0;
  const unsigned long debounceTime = 300;
  unsigned long rightPressStart = 0;
  bool rightPressed = false;
  
  uint32_t getLGAcCode(int temp, bool powerOn) {
      uint32_t code = 0x8800050; // Sign=0x88, Power=0, Mode=0 (Cool), Temp=0, Fan=5 (Auto)
      if (!powerOn) {
          code |= (3UL << 18); // Power Off
      }
      uint32_t tempBits = temp - 15;
      if (tempBits > 15) tempBits = 15;
      code |= (tempBits << 8);
      
      uint32_t sum = 0;
      uint32_t val = code >> 4;
      while (val > 0) {
          sum += (val & 0xF);
          val >>= 4;
      }
      code |= (sum & 0xF);
      return code;
  }
  
  void irCarrier(unsigned int duration) {
    unsigned long startTime = micros();
    while (micros() - startTime < duration) {
      digitalWrite(IR_BLASTER_PIN, HIGH);
      delayMicroseconds(13);
      digitalWrite(IR_BLASTER_PIN, LOW);
      delayMicroseconds(13);
    }
  }

  void sendLG(uint32_t code, uint8_t bits) {
    irCarrier(8400); // HDR mark
    delayMicroseconds(4200); // HDR space
    for (int i = bits - 1; i >= 0; i--) {
      irCarrier(550);
      if (code & (1UL << i)) {
        delayMicroseconds(1600);
      } else {
        delayMicroseconds(550);
      }
    }
    irCarrier(550);
    delayMicroseconds(550);
  }

  void sendAcState() {
    uint32_t code = getLGAcCode(acTemp, acPower);
    sendLG(code, 28);
  }

  void updateDisplay() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Title bar
    display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(28, 1);
    display.print("LG AC REMOTE");
    display.setTextColor(SSD1306_WHITE);

    // Status
    display.setCursor(0, 14);
    display.print("Power: ");
    display.print(acPower ? "ON" : "OFF");

    display.setCursor(80, 14);
    display.print("Temp: ");
    display.print(acTemp);
    display.print("C");

    // Icons grid (using drawXBitmap as they are LSB-first)
    // UP (Temp Up)
    display.drawXBitmap(20, 30, icon_temp_up, 16, 16, SSD1306_WHITE);
    // DOWN (Temp Down)
    display.drawXBitmap(20, 50, icon_temp_down, 16, 16, SSD1306_WHITE);
    // SELECT (Exit)
    display.drawXBitmap(80, 30, icon_exit, 16, 16, SSD1306_WHITE);
    // RIGHT (Power long press)
    display.drawXBitmap(80, 50, icon_power_ac, 16, 16, SSD1306_WHITE);
    
    // Labels for icons
    display.setCursor(40, 34); display.print("UP");
    display.setCursor(40, 54); display.print("DN");
    display.setCursor(100, 34); display.print("EX");
    display.setCursor(100, 54); display.print("PWR");

    display.display();
  }

  void acSetup() {
    Serial.begin(115200);
    pinMode(IR_BLASTER_PIN, OUTPUT);
    digitalWrite(IR_BLASTER_PIN, LOW);

    pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
    pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
    pinMode(BTN_PIN_RIGHT, INPUT_PULLUP);
    pinMode(BUTTON_SELECT_PIN, INPUT_PULLUP);

    acTemp = 24;
    acPower = false;
    rightPressed = false;
    
    updateDisplay();
    Serial.println("LG AC Remote mode entered");
  }

  void acLoop() {
    unsigned long currentMillis = millis();

    // UP button: Temp UP
    if (digitalRead(BUTTON_UP_PIN) == LOW && currentMillis - lastButtonPress > debounceTime) {
      if (acTemp < 30) acTemp++;
      lastButtonPress = currentMillis;
      updateDisplay();
      if (acPower) sendAcState();
      while (digitalRead(BUTTON_UP_PIN) == LOW);
    }

    // DOWN button: Temp DOWN
    if (digitalRead(BUTTON_DOWN_PIN) == LOW && currentMillis - lastButtonPress > debounceTime) {
      if (acTemp > 16) acTemp--;
      lastButtonPress = currentMillis;
      updateDisplay();
      if (acPower) sendAcState();
      while (digitalRead(BUTTON_DOWN_PIN) == LOW);
    }

    // RIGHT button: Power ON/OFF (long press)
    if (digitalRead(BTN_PIN_RIGHT) == LOW) {
      if (!rightPressed) {
        rightPressed = true;
        rightPressStart = currentMillis;
      } else if (currentMillis - rightPressStart > 800) {
        // Long press detected
        acPower = !acPower;
        updateDisplay();
        sendAcState();
        while (digitalRead(BTN_PIN_RIGHT) == LOW); // Wait for release
        rightPressed = false;
        lastButtonPress = millis();
      }
    } else {
      rightPressed = false;
    }
  }

}
