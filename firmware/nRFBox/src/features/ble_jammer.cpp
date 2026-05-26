/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"
#include "../core/icon.h"

namespace BleJammer {

  enum OperationMode { DEACTIVE_MODE, BLE_MODULE, Bluetooth_MODULE };
  OperationMode currentMode = DEACTIVE_MODE;

  const byte bluetooth_channels[] = {32, 34, 46, 48, 50, 52, 0, 1, 2, 4, 6, 8, 22, 24, 26, 28, 30, 74, 76, 78, 80};
  const byte ble_channels[] = {2, 26, 80};

  const byte BLE_channels[] = {2, 26, 80}; 
  byte channelGroup1[] = {2, 5, 8, 11};    
  byte channelGroup2[] = {26, 29, 32, 35}; 
  byte channelGroup3[] = {80, 83, 86, 89}; 

  volatile bool modeChangeRequested = false;

  unsigned long lastJammingTime = 0;
  const unsigned long jammingInterval = 10;

  unsigned long lastButtonPressTime = 0;
  const unsigned long debounceDelay = 500;

  void IRAM_ATTR handleButtonPress() {
    unsigned long currentTime = millis();
    if (currentTime - lastButtonPressTime > debounceDelay) {
      modeChangeRequested = true;
      lastButtonPressTime = currentTime;
    }
  }

  void configureRadio(RF24 &radio, const byte* channels, size_t size) {
    configureNrf(radio); 
    radio.printPrettyDetails(); 
    for (size_t i = 0; i < size; i++) {
      radio.setChannel(channels[i]);
      radio.startConstCarrier(RF24_PA_MAX, channels[i]);
    }
  }

  void initializeRadiosMultiMode() {
    if (RadioA.begin()) {
      configureRadio(RadioA, channelGroup1, sizeof(channelGroup1));
    }
    if (RadioB.begin()) {
      configureRadio(RadioB, channelGroup2, sizeof(channelGroup2));
    }
    if (RadioC.begin()) {
      configureRadio(RadioC, channelGroup3, sizeof(channelGroup3));
    }
  }

  void initializeRadios() {
    if (currentMode != DEACTIVE_MODE) { 
      initializeRadiosMultiMode();
    } else if (currentMode == DEACTIVE_MODE) {
      RadioA.powerDown();
      RadioB.powerDown();
      RadioC.powerDown();
      delay(100);
    } 
  }

  void jammer(RF24 &radio, const byte* channels, size_t size) {
    const char text[] = "xxxxxxxxxxxxxxxx";
    for (size_t i = 0; i < size; i++) {
      radio.setChannel(channels[i]);
      radio.write(&text, sizeof(text));
    }
  }

  void updateOLED() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 2);
    display.print("Mode:");
    display.setCursor(60, 2);
    display.print("[");
    display.print(currentMode == BLE_MODULE ? "BLE" : currentMode == Bluetooth_MODULE ? "Bluetooth" : "Deactive");
    display.print("]");

    display.setCursor(0, 27);
    display.print("Radio 1: ");
    display.setCursor(70, 27);
    display.print(RadioA.isChipConnected() ? "Active" : "Inactive");

    display.setCursor(0, 42);
    display.print("Radio 2: ");
    display.setCursor(70, 42);
    display.print(RadioB.isChipConnected() ? "Active" : "Inactive");

    display.setCursor(0, 56);
    display.print("Radio 3: ");
    display.setCursor(70, 56);
    display.print(RadioC.isChipConnected() ? "Active" : "Inactive");

    display.display();
  }

  void checkModeChange() {
    if (modeChangeRequested) {
      modeChangeRequested = false;
      currentMode = static_cast<OperationMode>((currentMode + 1) % 3);
      initializeRadios();
      updateOLED();
    }
  }

  void blejammerSetup() {
    Serial.begin(115200);

    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();
    esp_wifi_disconnect();

    pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(BUTTON_UP_PIN), handleButtonPress, FALLING);

    initializeRadios();
    updateOLED();
  }

  void blejammerLoop() {
    checkModeChange();

    if (currentMode == BLE_MODULE) {
      int randomIndex = random(0, sizeof(ble_channels) / sizeof(ble_channels[0]));
      byte channel = ble_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (currentMode == Bluetooth_MODULE) {
      int randomIndex = random(0, sizeof(bluetooth_channels) / sizeof(bluetooth_channels[0]));
      byte channel = bluetooth_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    }
  }
}
