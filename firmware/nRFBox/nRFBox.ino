/* ____________________________
   This software is licensed under the MIT License:
   https://github.com/cifertech/nrfbox
   ________________________________________ */

#include "src/core/icon.h"
#include "src/core/setting.h"
#include "src/core/config.h"

extern uint8_t oledBrightness;

const int NUM_ITEMS = 14;
const int MAX_ITEM_LENGTH = 20;

const unsigned char* bitmap_icons[NUM_ITEMS] = {
  bitmap_icon_scanner, bitmap_icon_analyzer, bitmap_icon_jammer, bitmap_icon_kill,
  bitmap_icon_ble_jammer, bitmap_icon_spoofer, bitmap_icon_apple, bitmap_icon_ble,
  bitmap_icon_wifi, bitmap_icon_wifi_jammer, bitmap_icon_signal,
  bitmap_icon_about, bitmap_icon_setting, bitmap_icon_ac
};

char menu_items[NUM_ITEMS][MAX_ITEM_LENGTH] = {  
  "Scanner", "Analyzer", "WLAN Jammer", "Proto Kill", "BLE Jammer",
  "BLE Spoofer", "Sour Apple", "BLE Scan", "WiFi Scan", 
  "Deauther", "IR Blaster", "About", "Setting", "LG AC Remote"
};

void (*menu_functions[NUM_ITEMS])() = {
  Scanner::scannerSetup, Analyzer::analyzerSetup, Jammer::jammerSetup,
  ProtoKill::blackoutSetup, BleJammer::blejammerSetup, Spoofer::spooferSetup,
  SourApple::sourappleSetup, BleScan::blescanSetup, WifiScan::wifiscanSetup, 
  Deauther::deautherSetup, IrBlaster::irBlasterSetup,
  utils, Setting::settingSetup, LgAcRemote::acSetup
};

void (*menu_loop_functions[NUM_ITEMS])() = {
  Scanner::scannerLoop, Analyzer::analyzerLoop, Jammer::jammerLoop,
  ProtoKill::blackoutLoop, BleJammer::blejammerLoop, Spoofer::spooferLoop,
  SourApple::sourappleLoop, BleScan::blescanLoop, WifiScan::wifiscanLoop, 
  Deauther::deautherLoop, IrBlaster::irBlasterLoop,
  nullptr, Setting::settingLoop, LgAcRemote::acLoop
};

int item_selected = 0;
int current_screen = 0;
unsigned long last_button_time = 0;
const unsigned long DEBOUNCE_DELAY = 150; 
const unsigned long POST_PRESS_DELAY = 200; 
                
void drawMenu() {
  display.clearDisplay();
  if (current_screen != 0) return;

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  // Top bar
  display.fillRect(0, 0, 128, 8, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  
  char versionStr[16];
  for (size_t i = 0; i < sizeof(txt_v); i++) {
    versionStr[i] = (char)txt_v[i];
  }
  versionStr[sizeof(txt_v)] = '\0';

  char nameStr[16];
  for (size_t i = 0; i < sizeof(txt_n); i++) {
    nameStr[i] = (char)txt_n[i];
  }
  nameStr[sizeof(txt_n)] = '\0';

  display.setCursor(2, 0);
  display.print(nameStr);
  
  int version_width = strlen(versionStr) * 6;
  display.setCursor(128 - version_width - 2, 0);
  display.print(versionStr);
  
  display.setTextColor(SSD1306_WHITE);
  display.drawFastHLine(0, 8, 128, SSD1306_WHITE);

  const int icons_per_row = 3;
  const int icons_per_col = 2;
  const int max_display_items = icons_per_row * icons_per_col; 

  int selected_col = item_selected % icons_per_row;
  int selected_row = (item_selected / icons_per_row) % icons_per_col;
  if (item_selected == NUM_ITEMS) {
    selected_row = 1; 
  }
  int highlight_x = 13 + selected_col * 40;
  int highlight_y = 14 + selected_row * 24;

  int start_row = (item_selected / icons_per_row) - selected_row;
  if (start_row < 0) start_row = 0;
  int total_rows = (NUM_ITEMS + icons_per_row - 1) / icons_per_row;
  if (start_row > total_rows - icons_per_col) start_row = total_rows - icons_per_col;
  if (start_row < 0) start_row = 0; 
  int start_item = start_row * icons_per_row;
  int end_item = min(NUM_ITEMS, start_item + max_display_items);

  for (int i = start_item; i < end_item; i++) {
    int idx = i - start_item; 
    int row = idx / icons_per_row;
    int col = idx % icons_per_row;
    int x_pos = 13 + col * 40;
    int y_pos = 14 + row * 24;
    display.drawXBitmap(x_pos, y_pos, bitmap_icons[i], 16, 16, SSD1306_WHITE);
  }

  // Selection highlight
  display.drawRoundRect(highlight_x - 3, highlight_y - 3, 22, 22, 3, SSD1306_WHITE);

  // Item name at bottom
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  int name_width = strlen(menu_items[item_selected]) * 6;
  int name_x = (128 - name_width) / 2;
  display.setCursor(name_x, 56);
  display.print(menu_items[item_selected]);

  // Scrollbar
  display.drawRect(124, 18, 4, 38, SSD1306_WHITE);
  int bar_height = 38 / total_rows;
  display.fillRect(124, 18 + (bar_height * start_row), 4, bar_height, SSD1306_WHITE);

  if (start_row > 0) {
    display.setCursor(124, 10);
    display.print(".");
  }
  if (start_row < total_rows - 1) {
    display.setCursor(124, 56);
    display.print(".");
  }
  display.display();

  setRadiosNeutralState();
}

bool readButton(int pin) {
  if (digitalRead(pin) == LOW && (millis() - last_button_time > DEBOUNCE_DELAY)) {
    last_button_time = millis();
    delay(POST_PRESS_DELAY); 
    return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  ledSetup();
  initAllRadios();
  EEPROM.begin(512);
  oledBrightness = EEPROM.read(1);
  
  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(oledBrightness);
  display.setTextColor(SSD1306_WHITE);
  
  conf();
  pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
  pinMode(BUTTON_SELECT_PIN, INPUT_PULLUP);
  pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);
  pinMode(BTN_PIN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_PIN_LEFT, INPUT_PULLUP);
  drawMenu();
}

void loop() {
  if (current_screen == 0) {
    const int icons_per_row = 3;

    if (readButton(BTN_PIN_LEFT)) {
      item_selected = max(0, item_selected - 1);
      drawMenu();
    }
    if (readButton(BTN_PIN_RIGHT)) {
      item_selected = min(NUM_ITEMS - 1, item_selected + 1);
      drawMenu();
    }
    if (readButton(BUTTON_UP_PIN)) {
      item_selected = max(0, item_selected - icons_per_row);
      drawMenu();
    }
    if (readButton(BUTTON_DOWN_PIN)) {
      item_selected = min(NUM_ITEMS - 1, item_selected + icons_per_row);
      drawMenu();
    }
    if (readButton(BUTTON_SELECT_PIN)) {
      current_screen = 1;
      for (int cycle = 0; cycle < 2; cycle++) { 
        for (int i = 0; i < 3; i++) {
          display.clearDisplay();
          display.setTextSize(1);
          display.setTextColor(SSD1306_WHITE);
          display.setCursor(30, 28);
          display.print("Loading");
    
          String dots = "";
          for (int j = 0; j <= i; j++) {
            dots += ".";
            setLedColour("white");
          }
          setLedColour("0");
          
          display.setCursor(73, 28);
          display.print(dots);
    
          display.display();
          delay(200); 
        }
      }
      menu_functions[item_selected]();
      
      while (current_screen == 1) {
        if (menu_loop_functions[item_selected]) {
          menu_loop_functions[item_selected]();
        }
        if (readButton(BUTTON_SELECT_PIN)) {
          current_screen = 0;
          break;
        }
      }
      drawMenu();
    }
  }
}
