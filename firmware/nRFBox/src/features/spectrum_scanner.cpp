/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"
#include "../core/icon.h"
#include "../core/setting.h"

namespace Scanner {
  #define CHANNELS 64
  int channel[CHANNELS];

  int line;
  char grey[] = " .:-=+*aRW";

  #define _NRF24_CONFIG   0x00
  #define _NRF24_EN_AA    0x01
  #define _NRF24_RF_CH    0x05
  #define _NRF24_RF_SETUP 0x06
  #define _NRF24_RPD      0x09

  #define EEPROM_ADDRESS_SENSOR_ARRAY 2

  byte sensorArray[129];

  unsigned long lastSaveTime = 0;
  const unsigned long saveInterval = 5000;

  byte getRegister(byte r) {
    byte c;
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer(r & 0x1F);
    c = SPI.transfer(0);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
    return c;
  }

  void setRegister(byte r, byte v) {
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer((r & 0x1F) | 0x20);
    SPI.transfer(v);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
  }

  void powerUp(void) {
    setRegister(_NRF24_CONFIG, getRegister(_NRF24_CONFIG) | 0x02);
    delayMicroseconds(130);
  }

  void powerDown(void) {
    setRegister(_NRF24_CONFIG, getRegister(_NRF24_CONFIG) & ~0x02);
  }

  void enable(void) {
    digitalWrite(NRF_CE_PIN_A, HIGH);
  }

  void disable(void) {
    digitalWrite(NRF_CE_PIN_A, LOW);
  }

  void setRX(void) {
    setRegister(_NRF24_CONFIG, getRegister(_NRF24_CONFIG) | 0x01);
    enable();
    delayMicroseconds(100);
  }

  void scanChannels(void) {
    disable();

    memset(channel, 0, sizeof(channel));

    const int samplesPerChannel = 50;

    for (int i = 0; i < CHANNELS; i++) {
      RadioA.setChannel((128 * i) / CHANNELS); // Use RF24 setChannel

      for (int j = 0; j < samplesPerChannel; j++) {
        // Check Select button in inner loop
        static unsigned long lastDebounceTimeSelect = 0;
        const unsigned long debounceDelay = 200;
        
        if (digitalRead(BUTTON_SELECT_PIN) == LOW) {
          unsigned long currentMillis = millis();
          if ((currentMillis - lastDebounceTimeSelect) > debounceDelay) {
            Serial.println("Select button pressed, exiting scanChannels");
            lastDebounceTimeSelect = currentMillis;
            return; // Exit immediately
          }
        }
        setRX();
        delayMicroseconds(100);
        disable();
        channel[i] += getRegister(_NRF24_RPD);
      }

      channel[i] = (channel[i] * 100) / samplesPerChannel;
    }
  }

  void outputChannels(void) {
    int norm = 0;

    for (int i = 0; i < CHANNELS; i++) {
      if (channel[i] > norm) {
        norm = channel[i];
      }
    }

    byte drawHeight = map(norm, 0, 64, 0, 64);

    for (byte count = 126; count > 0; count--) {
      sensorArray[count] = sensorArray[count - 1];
    }
    sensorArray[0] = drawHeight;

    display.clearDisplay();

    display.drawLine(0, 0, 0, 63, SSD1306_WHITE);
    display.drawLine(127, 0, 127, 63, SSD1306_WHITE);

    for (byte count = 0; count < 64; count += 10) {
      display.drawLine(127, count, 122, count, SSD1306_WHITE);
      display.drawLine(0, count, 5, count, SSD1306_WHITE);
    }

    for (byte count = 10; count < 127; count += 10) {
      display.drawPixel(count, 0, SSD1306_WHITE);
      display.drawPixel(count, 63, SSD1306_WHITE);
    }

    for (byte count = 0; count < 127; count++) {
      display.drawLine(127 - count, 63, 127 - count, 63 - sensorArray[count], SSD1306_WHITE);
      setLedColour("purple");
    }

    setLedColour("0");

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(12, 12);
    display.print("[");
    display.print(norm);
    display.print("]");

    display.display();
  }

  void loadPreviousGraph() {
    EEPROM.begin(128 + EEPROM_ADDRESS_SENSOR_ARRAY);
    for (byte i = 0; i < 128; i++) {
      sensorArray[i] = EEPROM.read(EEPROM_ADDRESS_SENSOR_ARRAY + i);
    }
  }

  void saveGraphToEEPROM() {
    EEPROM.begin(128 + EEPROM_ADDRESS_SENSOR_ARRAY);
    for (byte i = 0; i < 128; i++) {
      EEPROM.write(EEPROM_ADDRESS_SENSOR_ARRAY + i, sensorArray[i]);
    }
    EEPROM.commit();
  }

  void scannerSetup() {
    Serial.begin(115200);

    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();

    for (byte count = 0; count <= 128; count++) {
      sensorArray[count] = 0;
    }

    SPI.begin(18, 19, 23, NRF_CSN_PIN_A);
    SPI.setDataMode(SPI_MODE0);
    SPI.setFrequency(16000000);
    SPI.setBitOrder(MSBFIRST);

    RadioA.begin(); // Initialize RadioA
    disable();

    powerUp();
    setRegister(_NRF24_EN_AA, 0x0);
    setRegister(_NRF24_RF_SETUP, 0x0F);

    loadPreviousGraph();
  }

  void scannerLoop() {
    static unsigned long lastDebounceTimeSelect = 0;
    const unsigned long debounceDelay = 200; // Match Jammer/Analyzer

    // Check Select button before scanning
    if (digitalRead(BUTTON_SELECT_PIN) == LOW) {
      unsigned long currentMillis = millis();
      if ((currentMillis - lastDebounceTimeSelect) > debounceDelay) {
        Serial.println("Select button pressed, exiting Scanner");
        lastDebounceTimeSelect = currentMillis;
        return; // Exit to main loop
      }
    }

    scanChannels();

    // Check Select button after scanning
    if (digitalRead(BUTTON_SELECT_PIN) == LOW) {
      unsigned long currentMillis = millis();
      if ((currentMillis - lastDebounceTimeSelect) > debounceDelay) {
        Serial.println("Select button pressed, exiting Scanner");
        lastDebounceTimeSelect = currentMillis;
        return; // Exit to main loop
      }
    }

    outputChannels();

    // Skip EEPROM save if Select was pressed
    if (digitalRead(BUTTON_SELECT_PIN) == LOW && (millis() - lastDebounceTimeSelect) > debounceDelay) {
      return;
    }

    if (millis() - lastSaveTime > saveInterval) {
      saveGraphToEEPROM();
      lastSaveTime = millis();
    }
  }
}
