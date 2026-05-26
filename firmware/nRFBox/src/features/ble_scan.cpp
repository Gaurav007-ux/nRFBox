/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"
#include "../core/icon.h"

namespace BleScan {

BLEScan* scan;
BLEScanResults results;

int selectedIndex = 0;
int displayStartIndex = 0;
bool showDetails = false;
unsigned long scanStartTime = 0;
const unsigned long scanDuration = 5000;
bool scanComplete = false;

unsigned long lastDebounce = 0;
unsigned long debounce_Delay = 200;

void blescanSetup() {
  Serial.begin(115200);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  BLEDevice::init("");
  scan = BLEDevice::getScan();
  scan->setActiveScan(true);
  
  pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
  pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
  pinMode(BTN_PIN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_PIN_LEFT, INPUT_PULLUP);

  
  for (int cycle = 0; cycle < 3; cycle++) { 
    for (int i = 0; i < 3; i++) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 2);
      display.print("Scanning BLE");

      String dots = "";
      for (int j = 0; j <= i; j++) {
        dots += ".";
        setLedColour("white");
      }
      setLedColour("0");
      
      display.setCursor(75, 2);
      display.print(dots);

      display.display();
      delay(300); 
    }
  }

  scanStartTime = millis();
  scan->start(scanDuration / 1000, false);
}

void blescanLoop() {
  unsigned long currentMillis = millis();
  if (currentMillis - scanStartTime >= scanDuration && !scanComplete) {
    scanComplete = true;
    results = scan->getResults();
    scan->stop();
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 2);
    display.print("Scan complete.");
    display.display();
  }

  if (currentMillis - lastDebounce > debounce_Delay) {
    if (digitalRead(BUTTON_UP_PIN) == LOW) {
      if (selectedIndex > 0) {
        selectedIndex--;
        if (selectedIndex < displayStartIndex) {
          displayStartIndex--;
        }
      }
      lastDebounce = currentMillis;
    } else if (digitalRead(BUTTON_DOWN_PIN) == LOW) {
      if (selectedIndex < results.getCount() - 1) {
        selectedIndex++;
        if (selectedIndex >= displayStartIndex + 5) {
          displayStartIndex++;
        }
      }
      lastDebounce = currentMillis;
    } else if (digitalRead(BTN_PIN_RIGHT) == LOW) {
      showDetails = true;
      lastDebounce = currentMillis;
    }
  }

  if (!showDetails && scanComplete) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 2);
    display.print("BLE Devices:");

    int deviceCount = results.getCount();
    for (int i = 0; i < 5; i++) {
      int deviceIndex = i + displayStartIndex;
      if (deviceIndex >= deviceCount) break;
      BLEAdvertisedDevice device = results.getDevice(deviceIndex);
      String deviceName = device.getName().c_str();
      if (deviceName.length() == 0) {
        deviceName = "No Name";
      }
      String deviceInfo = deviceName.substring(0, 7) + " | RSSI " + String(device.getRSSI());
      if (deviceIndex == selectedIndex) {
        display.setCursor(0, 15 + i * 10);
        display.print(">");
      }
      display.setCursor(10, 15 + i * 10);
      display.print(deviceInfo);
    }
    display.display();
  }

  if (showDetails) {
    BLEAdvertisedDevice device = results.getDevice(selectedIndex);
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 2);
    display.print("Device Details:");
    
    String name = "Name: " + String(device.getName().c_str());
    String address = "Addr: " + String(device.getAddress().toString().c_str());
    String rssi = "RSSI: " + String(device.getRSSI());
    display.setCursor(0, 14);
    display.print(name);
    display.setCursor(0, 24);
    display.print(address);
    display.setCursor(0, 34);
    display.print(rssi);
    display.setCursor(0, 46);
    display.print("Press LEFT to go back");
    display.display();

    if (digitalRead(BTN_PIN_LEFT) == LOW) {
      showDetails = false;
      lastDebounce = currentMillis;
      }
    }  
  }  
}
