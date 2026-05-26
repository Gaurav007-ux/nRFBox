/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"
#include "../core/icon.h"
#include "../core/setting.h"

namespace Jammer {

  const int num_channels = 64;
  int value[num_channels];
  int valuesDisplay[32];
  int channels = 1;
  const int num_reps = 50;
  bool jamming = false;
  const byte address[6] = "00001";

  const byte wlanchannels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};
  const byte wifi_channels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 1, 2, 3, 4, 5, 6, 7};

  byte wifiGroup1[] = {1, 2, 3, 4};
  byte wifiGroup2[] = {5, 6, 7, 8};
  byte wifiGroup3[] = {9, 10, 11, 12};

  uint8_t dataRateIndex = 0;
  uint8_t paLevelIndex = 0;

  int menuIndex = 0;
  const char* menuItems[] = {"Channel:", "PA Level:", "Data Rate:", "Jamming:"};
  const int menuSize = 4;

  unsigned long lastDebounceTimeBT1 = 0;
  unsigned long lastDebounceTimeBT2 = 0;
  unsigned long lastDebounceTimeBT3 = 0;
  unsigned long lastDebounceTimeBT4 = 0;
  unsigned long debounceDelay = 200;

  void setRadioParameters() {
    switch (dataRateIndex) {
      case 0: RadioA.setDataRate(RF24_250KBPS); RadioB.setDataRate(RF24_250KBPS); RadioC.setDataRate(RF24_250KBPS); break;
      case 1: RadioA.setDataRate(RF24_1MBPS); RadioB.setDataRate(RF24_1MBPS); RadioC.setDataRate(RF24_1MBPS); break;
      case 2: RadioA.setDataRate(RF24_2MBPS); RadioB.setDataRate(RF24_2MBPS); RadioC.setDataRate(RF24_2MBPS); break;
    }

    switch (paLevelIndex) {
      case 0: RadioA.setPALevel(RF24_PA_MIN); RadioB.setPALevel(RF24_PA_MIN); RadioC.setPALevel(RF24_PA_MIN); break;
      case 1: RadioA.setPALevel(RF24_PA_LOW); RadioB.setPALevel(RF24_PA_LOW); RadioC.setPALevel(RF24_PA_LOW); break;
      case 2: RadioA.setPALevel(RF24_PA_HIGH); RadioB.setPALevel(RF24_PA_HIGH); RadioC.setPALevel(RF24_PA_HIGH); break;
      case 3: RadioA.setPALevel(RF24_PA_MAX); RadioB.setPALevel(RF24_PA_MAX); RadioC.setPALevel(RF24_PA_MAX); break;
    }
  }

  void radioSetChannel(int channels) {
    RadioA.setChannel(channels);
    RadioB.setChannel(channels);
    RadioC.setChannel(channels);
  }

  void changeChannelNext() {
    channels = (channels % 14) + 1;
    Serial.println("Channel: " + String(channels));
  }

  void changeChannelPrev() {
    channels = (channels - 2 + 14) % 14 + 1;
    Serial.println("Channel: " + String(channels));
  }

  void toggleJamming() {
    jamming = !jamming;
    Serial.println(jamming ? "Jamming started" : "Jamming stopped");
    setLedColour(jamming ? "red" : "0");
    if (jamming) {
      RadioA.powerUp();
      RadioB.powerUp();
      RadioC.powerUp();
      setRadioParameters();
    } else {
      RadioA.stopListening();
      RadioA.powerDown();
      RadioB.stopListening();
      RadioB.powerDown();
      RadioC.stopListening();
      RadioC.powerDown();
    }
  }

  void changeDataRateNext() {
    dataRateIndex = (dataRateIndex + 1) % 3;
    setRadioParameters();
    Serial.println("Data rate changed to: " + String(dataRateIndex));
  }

  void changeDataRatePrev() {
    dataRateIndex = (dataRateIndex - 1 + 3) % 3;
    setRadioParameters();
    Serial.println("Data rate changed to: " + String(dataRateIndex));
  }

  void changePALevelNext() {
    paLevelIndex = (paLevelIndex + 1) % 4;
    setRadioParameters();
    Serial.println("PA level changed to: " + String(paLevelIndex));
  }

  void changePALevelPrev() {
    paLevelIndex = (paLevelIndex - 1 + 4) % 4;
    setRadioParameters();
    Serial.println("PA level changed to: " + String(paLevelIndex));
  }

  void navigateUp() {
    menuIndex = (menuIndex - 1 + menuSize) % menuSize;
    Serial.println("Navigate Up: menuIndex = " + String(menuIndex));
  }

  void navigateDown() {
    menuIndex = (menuIndex + 1) % menuSize;
    Serial.println("Navigate Down: menuIndex = " + String(menuIndex));
  }

  void changeOptionRight() {
    if (menuIndex == 0) {
      changeChannelNext();
    } else if (menuIndex == 1) {
      changePALevelNext();
    } else if (menuIndex == 2) {
      changeDataRateNext();
    } else if (menuIndex == 3) {
      toggleJamming();
    }
  }

  void changeOptionLeft() {
    if (menuIndex == 0) {
      changeChannelPrev();
    } else if (menuIndex == 1) {
      changePALevelPrev();
    } else if (menuIndex == 2) {
      changeDataRatePrev();
    } else if (menuIndex == 3) {
      toggleJamming();
    }
  }

  void handleButtonPress(int pin, unsigned long &lastDebounceTime, void (*callback)()) {
    int reading = digitalRead(pin);
    if (reading == LOW) {
      unsigned long currentTime = millis();
      if ((currentTime - lastDebounceTime) > debounceDelay) {
        Serial.println("Button press: Pin=" + String(pin) + ", Callback=" +
                       (pin == BUTTON_UP_PIN ? "navigateUp" :
                        pin == BTN_PIN_RIGHT ? "changeOptionRight" :
                        pin == BUTTON_DOWN_PIN ? "navigateDown" : "changeOptionLeft"));
        callback();
        lastDebounceTime = currentTime;
      }
    }
  }

  void jammer() {
    int methode = 1;

    if (methode == 1) {
      const char text[] = { 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55,
                            0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55 };
      for (int i = ((channels * 5) + 1); i < ((channels * 5) + 23); i++) {
        // Check buttons to allow immediate deactivation
        handleButtonPress(BTN_PIN_RIGHT, lastDebounceTimeBT2, changeOptionRight);
        handleButtonPress(BTN_PIN_LEFT, lastDebounceTimeBT4, changeOptionLeft);
        if (!jamming) break; // Exit loop if jamming is deactivated
        radioSetChannel(i);
        RadioA.write(&text, sizeof(text));
        RadioB.write(&text, sizeof(text));
        RadioC.write(&text, sizeof(text));
      }
    } else if (methode == 2) {
      // Check buttons to allow immediate deactivation
      handleButtonPress(BTN_PIN_RIGHT, lastDebounceTimeBT2, changeOptionRight);
      handleButtonPress(BTN_PIN_LEFT, lastDebounceTimeBT4, changeOptionLeft);
      if (!jamming) return; // Exit early if jamming is deactivated
      radioSetChannel(channels);
      int randomIndex = random(0, sizeof(wlanchannels) / sizeof(wlanchannels[0]));
      bool resultA = RadioA.write(&randomIndex, sizeof(randomIndex));
      bool resultB = RadioB.write(&randomIndex, sizeof(randomIndex));
      bool resultC = RadioC.write(&randomIndex, sizeof(randomIndex));
    } else if (methode == 3) {
      for (int i = 0; i < 22; i++) {
        // Check buttons to allow immediate deactivation
        handleButtonPress(BTN_PIN_RIGHT, lastDebounceTimeBT2, changeOptionRight);
        handleButtonPress(BTN_PIN_LEFT, lastDebounceTimeBT4, changeOptionLeft);
        if (!jamming) break; // Exit loop if jamming is deactivated
        int channelA = ((channels * 5) + 1) + i;
        int channelB = ((channels * 5) + 1) + i + 1;
        int channelC = ((channels * 5) + 1) + i + 2;

        int randomIndex = random(0, sizeof(wlanchannels) / sizeof(wlanchannels[0]));

        RadioA.setChannel(channelA);
        RadioB.setChannel(channelB);
        RadioC.setChannel(channelC);

        RadioA.write(&randomIndex, sizeof(randomIndex));
        RadioB.write(&randomIndex, sizeof(randomIndex));
        RadioC.write(&randomIndex, sizeof(randomIndex));
      }
    }
  }

  void updateDisplay() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.drawFastHLine(0, 0, 4, SSD1306_WHITE); display.drawFastVLine(0, 0, 4, SSD1306_WHITE);
    display.drawFastHLine(124, 0, 4, SSD1306_WHITE); display.drawFastVLine(127, 0, 4, SSD1306_WHITE);
    display.drawFastHLine(0, 63, 4, SSD1306_WHITE); display.drawFastVLine(0, 60, 4, SSD1306_WHITE);
    display.drawFastHLine(124, 63, 4, SSD1306_WHITE); display.drawFastVLine(127, 60, 4, SSD1306_WHITE);

    int xshift = 5;
    for (int i = 0; i < menuSize; i++) {
      int y = (i == 0) ? 10 : (i == 1) ? 25 : (i == 2) ? 40 : 55;
      if (menuIndex == i) {
        display.setCursor(0 + xshift, y);
        display.print(">");
        display.setCursor(8 + xshift, y);
        display.print(menuItems[i]);
      } else {
        display.setCursor(8 + xshift, y);
        display.print(menuItems[i]);
      }

      display.setCursor(75 + xshift, y);
      if (i == 0) {
        display.print("[");
        display.print(channels);
        display.print("]");
      } else if (i == 1) {
        switch (paLevelIndex) {
          case 0: display.print("MIN"); break;
          case 1: display.print("LOW"); break;
          case 2: display.print("HIGH"); break;
          case 3: display.print("MAX"); break;
        }
      } else if (i == 2) {
        switch (dataRateIndex) {
          case 0: display.print("250K"); break;
          case 1: display.print("1M"); break;
          case 2: display.print("2M"); break;
        }
      } else {
        display.print(jamming ? "Active" : "Disable");
      }
    }
    display.display();
  }

  void configure(RF24 &radio) {
    radio.begin();
    radio.openWritingPipe(0xFFFFFFFFFF);
    radio.setAutoAck(false);
    radio.stopListening();
    radio.setRetries(0, 0);
    radio.setPALevel(RF24_PA_MAX, true);
    radio.setDataRate(RF24_2MBPS);
    radio.setCRCLength(RF24_CRC_DISABLED);
    radio.printPrettyDetails();
  }

  void jammerSetup() {
    Serial.begin(115200);

    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();

    pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
    pinMode(BTN_PIN_RIGHT, INPUT_PULLUP);
    pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
    pinMode(BTN_PIN_LEFT, INPUT_PULLUP);

    SPI.begin(18, 19, 23, NRF_CSN_PIN_A);

    configure(RadioA);
    configure(RadioB);
    configure(RadioC);

    setRadioParameters();

    updateDisplay();
  }

  void jammerLoop() {
    handleButtonPress(BUTTON_UP_PIN, lastDebounceTimeBT1, navigateUp);
    handleButtonPress(BTN_PIN_RIGHT, lastDebounceTimeBT2, changeOptionRight);
    handleButtonPress(BUTTON_DOWN_PIN, lastDebounceTimeBT3, navigateDown);
    handleButtonPress(BTN_PIN_LEFT, lastDebounceTimeBT4, changeOptionLeft);

    updateDisplay();

    if (jamming) {
      jammer();
    }

    delay(50);
  }
}
