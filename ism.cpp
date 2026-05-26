/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "config.h"
#include "icon.h"
#include "setting.h"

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

    //delay(50);
  }
}

namespace ProtoKill {

  enum OperationMode {WiFi_MODULE, VIDEO_TX_MODULE, RC_MODULE, BLE_MODULE, Bluetooth_MODULE, USB_WIRELESS_MODULE, ZIGBEE_MODULE, NRF24_MODULE};
  OperationMode current_Mode = WiFi_MODULE;

  enum Operation {DEACTIVE_MODE, ACTIVE_MODE};
  Operation current = DEACTIVE_MODE;

  byte channelGroup_1[] = {2, 5, 8, 11};
  byte channelGroup_2[] = {26, 29, 32, 35};
  byte channelGroup_3[] = {80, 83, 86, 89};

  const byte bluetooth_channels[] = {32, 34, 46, 48, 50, 52, 0, 1, 2, 4, 6, 8, 22, 24, 26, 28, 30, 74, 76, 78, 80};
  const byte ble_channels[] = {2, 26, 80};
  const byte WiFi_channels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
  const byte usbWireless_channels[] = {40, 50, 60};
  const byte videoTransmitter_channels[] = {70, 75, 80};
  const byte rc_channels[] = {1, 3, 5, 7};
  const byte zigbee_channels[] = {11, 15, 20, 25};
  const byte nrf24_channels[] = {76, 78, 79};

  volatile bool ChangeRequested = false;
  volatile bool ChangeRequested1 = false;
  volatile bool ChangeRequested2 = false;

  unsigned long lastPressTime = 0;
  const unsigned long debounceDelay = 200;

  void IRAM_ATTR handleButton() {
    unsigned long currentTime = millis();
    if (currentTime - lastPressTime > debounceDelay) {
      ChangeRequested = true;
      lastPressTime = currentTime;
    }
  }

  void IRAM_ATTR handleButton1() {
    unsigned long currentTime = millis();
    if (currentTime - lastPressTime > debounceDelay) {
      ChangeRequested1 = true;
      lastPressTime = currentTime;
    }
  }

  void IRAM_ATTR handleButton2() {
    unsigned long currentTime = millis();
    if (currentTime - lastPressTime > debounceDelay) {
      if (current == DEACTIVE_MODE) {
        current = ACTIVE_MODE;
      } else {
        current = DEACTIVE_MODE;
      }
      lastPressTime = currentTime;
    }
  }

  void configure_Radio(RF24 &radio, const byte *channels, size_t size) {
    configureNrf(radio); 
    radio.printPrettyDetails(); 
    for (size_t i = 0; i < size; i++) {
      radio.setChannel(channels[i]);
      radio.startConstCarrier(RF24_PA_MAX, channels[i]);
    }
  }

  void initialize_MultiMode() {
    if (RadioA.begin()) {
      configure_Radio(RadioA, channelGroup_1, sizeof(channelGroup_1));
    }
    if (RadioB.begin()) {
      configure_Radio(RadioB, channelGroup_2, sizeof(channelGroup_2));
    }
    if (RadioC.begin()) {
      configure_Radio(RadioC, channelGroup_3, sizeof(channelGroup_3));
    }
  }

  void initialize_Radios() {
    if (current == ACTIVE_MODE) {
      initialize_MultiMode();
    } else if (current == DEACTIVE_MODE) {
      RadioA.powerDown();
      RadioB.powerDown();
      RadioC.powerDown();
      delay(100);
    }
  }

  void update_OLED() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(75, 0);
    if (current == ACTIVE_MODE) {
      display.print("-ACTIVE-");
    } else if (current == DEACTIVE_MODE) {
      display.print("-DEACTV-");
    }

    display.setCursor(0, 8);
    display.println("---------------------");
    display.setCursor(0, 0);
    display.print("[");

    display.drawBitmap(0, 0, bitmap_arrow_left, 128, 64, SSD1306_WHITE);
    display.drawBitmap(0, 0, bitmap_arrow_right, 128, 64, SSD1306_WHITE);

    display.setCursor(10, 0);
    switch (current_Mode) {
      case WiFi_MODULE:
        display.drawBitmap(0, 5, bitmap_wifi_jammer, 128, 64, SSD1306_WHITE);
        display.print("WiFi");
        break;
      case VIDEO_TX_MODULE:
        display.drawBitmap(0, 5, bitmap_cctv, 128, 64, SSD1306_WHITE);
        display.print("Video TX");
        break;
      case RC_MODULE:
        display.drawBitmap(0, 5, bitmap_rc, 128, 64, SSD1306_WHITE);
        display.print("RC");
        break;
      case BLE_MODULE:
        display.drawBitmap(0, 5, bitmap_ble_jammer, 128, 64, SSD1306_WHITE);
        display.print("BLE");
        break;
      case Bluetooth_MODULE:
        display.drawBitmap(0, 5, bitmap_bluetooth_jammer, 128, 64, SSD1306_WHITE);
        display.print("Bluetooth");
        break;
      case USB_WIRELESS_MODULE:
        display.drawBitmap(0, 5, bitmap_usb, 128, 64, SSD1306_WHITE);
        display.print("USB Wireless");
        break;
      case ZIGBEE_MODULE:
        display.drawBitmap(0, 5, bitmap_zigbee, 128, 64, SSD1306_WHITE);
        display.print("Zigbee");
        break;
      case NRF24_MODULE:
        display.drawBitmap(0, 5, bitmap_nrf24, 128, 64, SSD1306_WHITE);
        display.print("NRF24");
        break;
    }
    display.print("]");
    display.display();
  }

  void checkMode() {
    if (ChangeRequested) {
      ChangeRequested = false;
      current_Mode = static_cast<OperationMode>((current_Mode == 0) ? 7 : (current_Mode - 1));
      update_OLED();
    } else if (ChangeRequested1) {
      ChangeRequested1 = false;
      current_Mode = static_cast<OperationMode>((current_Mode + 1) % 8);
      update_OLED();
    }
  }

  void blackoutSetup() {
    Serial.begin(115200);

    esp_bt_controller_deinit();
    esp_wifi_stop();
    esp_wifi_deinit();
    esp_wifi_disconnect();

    pinMode(BTN_PIN_LEFT, INPUT_PULLUP);
    pinMode(BTN_PIN_RIGHT, INPUT_PULLUP);
    pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(BTN_PIN_LEFT), handleButton, FALLING);
    attachInterrupt(digitalPinToInterrupt(BTN_PIN_RIGHT), handleButton1, FALLING);
    attachInterrupt(digitalPinToInterrupt(BUTTON_UP_PIN), handleButton2, FALLING);

    initialize_Radios();
    update_OLED();
  }

  void blackoutLoop() {
    checkMode();

    static Operation lastMode = DEACTIVE_MODE;

    if (current != lastMode) {
      lastMode = current;
      initialize_Radios();
      update_OLED();
    }

    if (current_Mode == BLE_MODULE) {
      int randomIndex = random(0, sizeof(ble_channels) / sizeof(ble_channels[0]));
      byte channel = ble_channels[randomIndex];
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (current_Mode == Bluetooth_MODULE) {
      int randomIndex = random(0, sizeof(bluetooth_channels) / sizeof(bluetooth_channels[0]));
      byte channel = bluetooth_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (current_Mode == WiFi_MODULE) {
      int randomIndex = random(0, sizeof(WiFi_channels) / sizeof(WiFi_channels[0]));
      byte channel = WiFi_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (current_Mode == USB_WIRELESS_MODULE) {
      int randomIndex = random(0, sizeof(usbWireless_channels) / sizeof(usbWireless_channels[0]));
      byte channel = usbWireless_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (current_Mode == VIDEO_TX_MODULE) {
      int randomIndex = random(0, sizeof(videoTransmitter_channels) / sizeof(videoTransmitter_channels[0]));
      byte channel = videoTransmitter_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (current_Mode == RC_MODULE) {
      int randomIndex = random(0, sizeof(rc_channels) / sizeof(rc_channels[0]));
      byte channel = rc_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (current_Mode == ZIGBEE_MODULE) {
      int randomIndex = random(0, sizeof(zigbee_channels) / sizeof(zigbee_channels[0]));
      byte channel = zigbee_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    } else if (current_Mode == NRF24_MODULE) {
      int randomIndex = random(0, sizeof(nrf24_channels) / sizeof(nrf24_channels[0]));
      byte channel = nrf24_channels[randomIndex]; 
      RadioA.setChannel(channel);
      RadioB.setChannel(channel);
      RadioC.setChannel(channel);
    }
  }
}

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
