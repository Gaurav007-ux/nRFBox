/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "../core/config.h"
#include "../core/icon.h"

namespace WifiScan {
  
int currentIndex = 0;
int listStartIndex = 0;
bool isDetailView = false;
unsigned long scan_StartTime = 0;
const unsigned long scanTimeout = 2000;
bool isScanComplete = false;

unsigned long lastButtonPress = 0;
unsigned long debounceTime = 200;

void wifiscanSetup() {
  Serial.begin(115200);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  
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
      display.print("Scanning WiFi");

      String dots = "";
      for (int j = 0; j <= i; j++) {
        dots += ".";
        setLedColour("white");
      }
      setLedColour("0");
      
      display.setCursor(80, 2);
      display.print(dots);

      display.display();
      delay(300); 
    }
  }
  
  scan_StartTime = millis();
  isScanComplete = false;
}

void wifiscanLoop() {
  unsigned long currentMillis = millis();

  if (!isScanComplete && currentMillis - scan_StartTime < scanTimeout) {
    int foundNetworks = WiFi.scanNetworks();
    if (foundNetworks >= 0) {
      isScanComplete = true;
    }
  }

  if (currentMillis - lastButtonPress > debounceTime) {
    if (digitalRead(BUTTON_UP_PIN) == LOW) {
      if (currentIndex > 0) {
        currentIndex--;
        if (currentIndex < listStartIndex) {
          listStartIndex--;
        }
      }
      lastButtonPress = currentMillis;
    } else if (digitalRead(BUTTON_DOWN_PIN) == LOW) {
      if (currentIndex < WiFi.scanComplete() - 1) {
        currentIndex++;
        if (currentIndex >= listStartIndex + 5) {
          listStartIndex++;
        }
      }
      lastButtonPress = currentMillis;
    } else if (digitalRead(BTN_PIN_RIGHT) == LOW) {
      isDetailView = true;
      lastButtonPress = currentMillis;
    }
  }

  if (!isDetailView && isScanComplete) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 2);
    display.print("Wi-Fi Networks:");

    int networkCount = WiFi.scanComplete();
    for (int i = 0; i < 5; i++) {
      int currentNetworkIndex = i + listStartIndex;
      if (currentNetworkIndex >= networkCount) break;

      String networkName = WiFi.SSID(currentNetworkIndex);
      int rssi = WiFi.RSSI(currentNetworkIndex);

      String networkInfo = networkName.substring(0, 7);
      String networkrssi = " | RSSI " + String(rssi);

      if (currentNetworkIndex == currentIndex) {
        display.setCursor(0, 15 + i * 10);
        display.print(">");
      }
      display.setCursor(10, 15 + i * 10);
      display.print(networkInfo);
      display.setCursor(50, 15 + i * 10);
      display.print(networkrssi);
    }
    display.display();
  }

  if (isDetailView) {
    String networkName = WiFi.SSID(currentIndex);
    String networkBSSID = WiFi.BSSIDstr(currentIndex);
    int rssi = WiFi.RSSI(currentIndex);
    int channel = WiFi.channel(currentIndex);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 2);
    display.print("Network Details:");

    String name = "SSID: " + networkName;
    String bssid = "BSSID: " + networkBSSID;
    String signal = "RSSI: " + String(rssi);
    String ch = "Channel: " + String(channel);

    display.setCursor(0, 14);
    display.print(name);
    display.setCursor(0, 24);
    display.print(bssid);
    display.setCursor(0, 34);
    display.print(signal);
    display.setCursor(0, 44);
    display.print(ch);
    display.setCursor(0, 56);
    display.print("Press LEFT to go back");
    display.display();

    if (digitalRead(BTN_PIN_LEFT) == LOW) {
      isDetailView = false;
      lastButtonPress = currentMillis;
      }
    }
  }
}
