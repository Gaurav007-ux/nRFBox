/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"
#include "../core/icon.h"
#include "../core/setting.h"

namespace Analyzer {
  #define NRF24_CONFIG  0x00
  #define NRF24_EN_AA   0x01
  #define NRF24_RF_CH   0x05
  #define NRF24_RF_SETUP 0x06
  #define NRF24_RPD     0x09

  #define N 128
  uint8_t values[N];

  #define CHANNELS 64
  int channel[CHANNELS]; 

  byte getregister(byte r) {
    byte c;
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer(r & 0x1F);
    c = SPI.transfer(0);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
    return c;
  }

  void setregister(byte r, byte v) {
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer((r & 0x1F) | 0x20);
    SPI.transfer(v);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
  }

  void powerup(void) {
    setregister(NRF24_CONFIG, getregister(NRF24_CONFIG) | 0x02);
    delayMicroseconds(130);
  }

  void powerdown(void) {
    setregister(NRF24_CONFIG, getregister(NRF24_CONFIG) & ~0x02);
  }

  void ENable(void) {
    digitalWrite(NRF_CE_PIN_A, HIGH);
  }

  void DIsable(void) {
    digitalWrite(NRF_CE_PIN_A, LOW);
  }

  void setrx(void) {
    setregister(NRF24_CONFIG, getregister(NRF24_CONFIG) | 0x01);
    ENable();
    delayMicroseconds(100);
  }

  void ScanChannels(void) {
    DIsable();
    // Uncomment if needed: for (int j = 0; j < 10; j++) {
      for (int i = 0; i < CHANNELS; i++) {
        setLedColour("purple");
        RadioA.setChannel((128 * i) / CHANNELS); 
        setrx();
        delayMicroseconds(40);
        DIsable();
        if (getregister(NRF24_RPD) > 0) channel[i]++;
      }
      setLedColour("0");
    // }
  }

  void writeRegister(uint8_t reg, uint8_t value) {
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer(reg | 0x20);
    SPI.transfer(value);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
  }

  uint8_t readRegister(uint8_t reg) {
    digitalWrite(NRF_CSN_PIN_A, LOW);
    SPI.transfer(reg & 0x1F);
    uint8_t result = SPI.transfer(0x00);
    digitalWrite(NRF_CSN_PIN_A, HIGH);
    return result;
  }

  void setChannel(uint8_t channel) {
    writeRegister(NRF24_RF_CH, channel);
  }

  void powerUP() {
    uint8_t config = readRegister(NRF24_CONFIG);
    writeRegister(NRF24_CONFIG, config | 0x02);
    delay(5);
  }

  void powerDOWN() {
    uint8_t config = readRegister(NRF24_CONFIG);
    writeRegister(NRF24_CONFIG, config & ~0x02);
  }

  void startListening() {
    digitalWrite(NRF_CE_PIN_A, HIGH);
  }

  void stopListening() {
    digitalWrite(NRF_CE_PIN_A, LOW);
  }

  bool carrierDetected() {
    return readRegister(NRF24_RPD) & 0x01;
  }

  void analyzerSetup() {
    Serial.begin(115200);

    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();

    SPI.begin(18, 19, 23, NRF_CSN_PIN_A);
    SPI.setDataMode(SPI_MODE0);
    SPI.setFrequency(10000000);
    SPI.setBitOrder(MSBFIRST);

    digitalWrite(NRF_CSN_PIN_A, HIGH);
    digitalWrite(NRF_CE_PIN_A, LOW);

    RadioA.begin(); 
    DIsable();

    powerUP();
    writeRegister(NRF24_EN_AA, 0x00);
    writeRegister(NRF24_RF_SETUP, 0x03);
  }

  void analyzerLoop() {
    static unsigned long lastDebounceTimeSelect = 0;
    const unsigned long debounceDelay = 200; 

    ScanChannels();

    if (digitalRead(BUTTON_SELECT_PIN) == LOW) {
      unsigned long currentMillis = millis();
      if ((currentMillis - lastDebounceTimeSelect) > debounceDelay) {
        Serial.println("Select button pressed, exiting Analyzer");
        lastDebounceTimeSelect = currentMillis;
        return; 
      }
    }

    memset(values, 0, sizeof(uint8_t)*N);

    int n = 200;
    while (n--) {
      if (digitalRead(BUTTON_SELECT_PIN) == LOW) {
        unsigned long currentMillis = millis();
        if ((currentMillis - lastDebounceTimeSelect) > debounceDelay) {
          Serial.println("Select button pressed, exiting Analyzer");
          lastDebounceTimeSelect = currentMillis;
          break; 
        }
      }
      int i = N;
      while (i--) {
        if (digitalRead(BUTTON_SELECT_PIN) == LOW) {
          unsigned long currentMillis = millis();
          if ((currentMillis - lastDebounceTimeSelect) > debounceDelay) {
            Serial.println("Select button pressed, exiting Analyzer");
            lastDebounceTimeSelect = currentMillis;
            return; 
          }
        }
        setChannel(i);
        startListening();
        delayMicroseconds(128);
        stopListening();
        if (carrierDetected()) {
          ++values[i];
        }
      }
    }
    
    if (digitalRead(BUTTON_SELECT_PIN) == LOW && (millis() - lastDebounceTimeSelect) > debounceDelay) {
      return;
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    int barWidth = SCREEN_WIDTH / N;
    if (barWidth < 1) barWidth = 1;
    int x = 0;
    for (int i = 0; i < N; ++i) {
      int v = 63 - values[i] * 3;
      if (v < 0) {
        v = 0;
      }
      display.drawFastVLine(x, v - 10, 64 - v, SSD1306_WHITE);
      x += barWidth;
    }

    display.setTextSize(1);
    display.setCursor(0, 56);
    display.print("1...5...10...25..50...80...128");
    display.display();
  }
}
