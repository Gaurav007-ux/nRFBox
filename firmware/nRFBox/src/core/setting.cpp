/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "setting.h"
#include "icon.h"
#include "config.h"

bool ledActive = false;
uint8_t oledBrightness = 100;

RF24 RadioA(NRF_CE_PIN_A, NRF_CSN_PIN_A);
RF24 RadioB(NRF_CE_PIN_B, NRF_CSN_PIN_B);
RF24 RadioC(NRF_CE_PIN_C, NRF_CSN_PIN_C);

void setRadiosNeutralState() {
  RadioA.stopListening();
  RadioA.setAutoAck(false);
  RadioA.setRetries(0, 0);
  RadioA.powerDown(); 
  digitalWrite(NRF_CE_PIN_A, LOW); 

  RadioB.stopListening();
  RadioB.setAutoAck(false);
  RadioB.setRetries(0, 0);
  RadioB.powerDown(); 
  digitalWrite(NRF_CE_PIN_B, LOW); 

  RadioC.stopListening();
  RadioC.setAutoAck(false);
  RadioC.setRetries(0, 0);
  RadioC.powerDown(); 
  digitalWrite(NRF_CE_PIN_C, LOW); 
}

void configureNrf(RF24 &radio) {
  radio.begin();
  radio.setAutoAck(false);
  radio.stopListening();
  radio.setRetries(0, 0);
  radio.setPALevel(RF24_PA_MAX, true);
  radio.setDataRate(RF24_2MBPS);
  radio.setCRCLength(RF24_CRC_DISABLED);
}

void setupRadioA() {
  configureNrf(RadioA);
}

void setupRadioB() {
  configureNrf(RadioB);
}

void setupRadioC() {
  configureNrf(RadioC);
}

void initAllRadios() {
  setupRadioA();
  setupRadioB();
  setupRadioC();
}

void Str(uint8_t x, uint8_t y, const uint8_t* asciiArray, size_t len) {
  char buf[64]; 
  for (size_t i = 0; i < len && i < sizeof(buf) - 1; i++) {
    buf[i] = (char)asciiArray[i];
  }
  buf[len] = '\0';

  display.setCursor(x, y);
  display.print(buf);
}

void CenteredStr(uint8_t screenWidth, uint8_t y, const uint8_t* asciiArray, size_t len) {
  char buf[64];
  for (size_t i = 0; i < len && i < sizeof(buf) - 1; i++) {
    buf[i] = (char)asciiArray[i];
  }
  buf[len] = '\0';

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((screenWidth - w) / 2, y);
  display.print(buf);
}

void utils() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  Str(7, 7, Line_A, sizeof(Line_A));
  Str(12, 27, Line_B, sizeof(Line_B));
  Str(7, 47, Line_C, sizeof(Line_C));
  display.display();
}

void conf() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  
  display.setTextSize(2);
  CenteredStr(128, 10, txt_n, sizeof(txt_n));
  
  display.setTextSize(1);
  CenteredStr(128, 32, txt_c, sizeof(txt_c));
  CenteredStr(128, 50, txt_v, sizeof(txt_v));
  
  display.display();
  delay(3000);
  
  display.clearDisplay();
  display.drawBitmap(0, 0, cred, 128, 64, SSD1306_WHITE);
  display.display();
  delay(250);
}

namespace Setting {

#define EEPROM_ADDRESS_LED 0
#define EEPROM_ADDRESS_BRIGHTNESS 1

int currentOption = 0;
int totalOptions = 3; 

bool buttonUpPressed = false;
bool buttonDownPressed = false;
bool buttonSelectPressed = false;

void updateFirmware() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 5);
  display.print("Updating Firmware.");
  display.display();

  if (!SD.begin(SD_CS_PIN)) {
    display.setCursor(0, 22);
    display.print("[ SD Init Failed ]");
    display.display();
    delay(2000);
    return;
  }

  if (!SD.exists(FIRMWARE_FILE)) {
    display.setCursor(0, 22);
    display.print("[ File Not Found ]");
    display.display();
    delay(2000);
    return;
  }

  File firmware = SD.open(FIRMWARE_FILE);
  if (!firmware) {
    display.setCursor(0, 22);
    display.print("[ Open Failed ]");
    display.display();
    delay(2000);
    return;
  }

  if (firmware) {
    display.setCursor(0, 22);
    display.print("[ Wait a Moment ]");
    display.display();
  }

  if (!Update.begin(firmware.size())) {
    display.setCursor(0, 22);
    display.print("[ Update Init Failed ]");
    display.display();
    firmware.close();
    delay(2000);
    return;
  }

  Update.writeStream(firmware);
  if (Update.end(true)) {
    display.setCursor(0, 37);
    display.print("[ Update Success! ]");
    display.display();
    delay(1000);
    ESP.restart();
  } else {
    display.setCursor(0, 37);
    display.print("[ Update Failed ]");
    display.display();
    delay(2000);
  }

  firmware.close();
}

void toggleOption(int option) {
  if (option == 0) { 
    ledActive = !ledActive;
    EEPROM.write(EEPROM_ADDRESS_LED, ledActive);
    EEPROM.commit();
    Serial.print("LED is now ");
    Serial.println(ledActive ? "Enabled" : "Disabled");

  } else if (option == 1) { 
    uint8_t brightnessPercent = map(oledBrightness, 0, 255, 0, 100); 
    brightnessPercent += 10; 
    if (brightnessPercent > 100) brightnessPercent = 0; 
    oledBrightness = map(brightnessPercent, 0, 100, 0, 255); 

    display.ssd1306_command(SSD1306_SETCONTRAST);
    display.ssd1306_command(oledBrightness);
    EEPROM.write(EEPROM_ADDRESS_BRIGHTNESS, oledBrightness);
    EEPROM.commit();

    Serial.print("Brightness set to: ");
    Serial.print(brightnessPercent);
    Serial.println("%");

  } else if (option == 2) {
    updateFirmware();
  }
}

void handleButtons() {
  if (!digitalRead(BUTTON_UP_PIN)) {
    if (!buttonUpPressed) {
      buttonUpPressed = true;
      currentOption = (currentOption - 1 + totalOptions) % totalOptions;
    }
  } else {
    buttonUpPressed = false;
  }

  if (!digitalRead(BUTTON_DOWN_PIN)) {
    if (!buttonDownPressed) {
      buttonDownPressed = true;
      currentOption = (currentOption + 1) % totalOptions;
    }
  } else {
    buttonDownPressed = false;
  }

  if (!digitalRead(BTN_PIN_RIGHT)) {
    if (!buttonSelectPressed) {
      buttonSelectPressed = true;
      toggleOption(currentOption);
    }
  } else {
    buttonSelectPressed = false;
  }
}

void displayMenu() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 2);
  display.print("Settings:");

  if (currentOption == 0) {
    display.setCursor(0, 22);
    display.print("> LED: ");
  } else {
    display.setCursor(0, 22);
    display.print("  LED: ");
  }

  if (currentOption == 1) {
    display.setCursor(0, 37);
    display.print("> Brightness: ");
  } else {
    display.setCursor(0, 37);
    display.print("  Brightness: ");
  }

  if (currentOption == 2) {
    display.setCursor(0, 52);
    display.print("> Update Firmware");
  } else {
    display.setCursor(0, 52);
    display.print("  Update Firmware");
  }

  display.setCursor(80, 22);
  display.print(ledActive ? "Enabled" : "Disabled");

  display.setCursor(80, 37);
  uint8_t brightnessPercent = map(oledBrightness, 0, 255, 0, 100);
  display.print(brightnessPercent);
  display.print("%");

  display.display();
}

void settingSetup() {
  Serial.begin(115200);

  EEPROM.begin(512);

  ledActive = EEPROM.read(EEPROM_ADDRESS_LED);
  oledBrightness = EEPROM.read(EEPROM_ADDRESS_BRIGHTNESS);
  
  if (oledBrightness > 255) oledBrightness = 128; 
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(oledBrightness);

  pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
  pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
  pinMode(BTN_PIN_RIGHT, INPUT_PULLUP);
}

void settingLoop() {
  handleButtons();
  displayMenu();
  }
}
