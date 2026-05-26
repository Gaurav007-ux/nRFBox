<p align="center">
  <h1 align="center">📡 nRFBox</h1>
  <p align="center">
    <b>An All-in-One ESP32 RF Multi-Tool for Security Research & Wireless Analysis</b>
  </p>
  <p align="center">
    <a href="#features">Features</a> •
    <a href="#hardware">Hardware</a> •
    <a href="#wiring">Wiring</a> •
    <a href="#installation">Installation</a> •
    <a href="#usage">Usage</a> •
    <a href="#future-innovations">Future Innovations</a>
  </p>
</p>

---

## 🔍 Overview

**nRFBox** is a powerful, portable RF multi-tool built on the **ESP32** microcontroller with **triple nRF24L01+PA+LNA** radio modules. It combines 2.4 GHz ISM band analysis, BLE exploitation, WiFi reconnaissance, IR blasting, and protocol-level jamming into a single handheld device with an OLED display and 5-button navigation.

Designed for **security researchers**, **penetration testers**, and **RF enthusiasts**, nRFBox provides a comprehensive toolkit for wireless protocol analysis and testing — all running on a battery-powered, pocket-sized form factor.

---

## ✨ Features

nRFBox packs **14 tools** into a single device:

### 📻 ISM Band / nRF24 Tools
| Tool | Description |
|------|-------------|
| **Scanner** | Real-time 2.4 GHz spectrum scanner with rolling waveform display. Scans 64 channels with configurable sample rates and persists graph data to EEPROM. |
| **Analyzer** | 128-channel spectrum analyzer with bar-graph visualization. Provides detailed carrier detection across the full 2.4 GHz ISM band. |
| **WLAN Jammer** | Configurable 2.4 GHz WLAN channel jammer with adjustable channel (1–14), PA level (MIN/LOW/HIGH/MAX), data rate (250K/1M/2M), and multi-radio simultaneous transmission. |
| **Proto Kill** | Multi-protocol broadband jammer targeting WiFi, BLE, Bluetooth Classic, Zigbee, RC, USB Wireless, Video TX, and nRF24 channels with per-protocol channel hopping using all 3 radios. |

### 📱 Bluetooth / BLE Tools
| Tool | Description |
|------|-------------|
| **BLE Jammer** | Targeted BLE/Bluetooth Classic jammer using triple nRF24 radios on advertising channels (2, 26, 80) or full Bluetooth channel set. Supports BLE-only and Bluetooth-only modes. |
| **BLE Spoofer** | Spoofs BLE advertisement packets for 21 device profiles including Apple AirPods (all variants), Beats headphones, Samsung Galaxy Watch (4/5/6), and Google Fast Pair devices. Configurable advertising type (IND/D-HIGH/SCAN/NONCONN/D-LOW). |
| **Sour Apple** | Apple-specific BLE proximity notification flood attack. Generates randomized Apple notification packets with random MAC addresses at high frequency. |
| **BLE Scan** | Full BLE device scanner with scrollable device list, RSSI display, and detailed per-device view showing name, MAC address, and signal strength. |

### 🌐 WiFi Tools
| Tool | Description |
|------|-------------|
| **WiFi Scan** | Active WiFi network scanner with scrollable list view and detailed per-network information (SSID, BSSID, RSSI, Channel). |
| **Deauther** | WiFi deauthentication attack tool with network selection, real-time packet count, success rate tracking, automatic channel following, heap monitoring, and failure recovery. Uses raw 802.11 frame injection. |

### 🔴 Infrared Tools
| Tool | Description |
|------|-------------|
| **IR Blaster** | Multi-protocol IR transmitter supporting NEC and Sony SIRC protocols. Includes 11 pre-programmed TV power-off codes (Samsung, LG, Sony, Panasonic, Toshiba, Philips, Sharp, Vizio, TCL/RCA, and universal codes). Features single-target mode and "Blast All" TV-B-Gone style sequential transmission. |
| **LG AC Remote** | Dedicated LG air conditioner IR remote control with temperature adjustment (16–30°C), power toggle via long-press, and real-time state transmission using the LG AC protocol. |

### ⚙️ System
| Tool | Description |
|------|-------------|
| **Settings** | System configuration: LED enable/disable, OLED brightness (0–100%), and OTA firmware update via SD card. |
| **About** | Device information and credits. |

---

## 🔧 Hardware

### Bill of Materials (BOM)

| Component | Specification | Quantity | Notes |
|-----------|--------------|----------|-------|
| **ESP32-WROOM-32** | 38-pin DevKit v1 | 1 | Main MCU — WiFi + BLE + dual-core 240 MHz |
| **nRF24L01+PA+LNA** | With SMA antenna connector | 3 | 2.4 GHz ISM band radios — triple simultaneous TX/RX |
| **SSD1306 OLED** | 0.96" 128×64 I²C | 1 | Display (address: 0x3C) |
| **Push Buttons** | 6mm tactile switches | 5 | UP, DOWN, LEFT, RIGHT, SELECT navigation |
| **IR LED** | 940nm, 5mm | 1 | Infrared transmitter for IR Blaster & LG AC Remote |
| **Red LED** | 5mm standard | 1 | Status indicator (GPIO 13) |
| **Green LED** | 5mm standard | 1 | Status indicator (GPIO 14) |
| **MicroSD Card Module** | SPI interface | 1 | For OTA firmware updates |
| **Resistors** | 220Ω | 3 | Current limiting for LEDs and IR LED |
| **LiPo Battery** | 3.7V 1000mAh+ | 1 | Portable power (optional) |
| **USB-C Cable** | — | 1 | Programming and power |

### Microcontroller: ESP32-WROOM-32

The ESP32 was chosen for its unique combination of:
- **Dual-core Xtensa LX6** @ 240 MHz — handles radio control + UI rendering simultaneously
- **Built-in WiFi 802.11 b/g/n** — native WiFi scanning and raw frame injection
- **Built-in Bluetooth 4.2 + BLE** — native BLE scanning, advertising, and spoofing
- **18 GPIO pins** available — sufficient for 3 SPI radios + buttons + display + LEDs + IR
- **520 KB SRAM** — buffers for scan results and packet data
- **4 MB Flash** — plenty for firmware + icons + configuration
- **SPI bus** — shared across all 3 nRF24 radios with individual CE/CSN lines
- **EEPROM emulation** — persistent settings and scan data storage

### Radio Modules: nRF24L01+PA+LNA (×3)

Triple nRF24L01+ modules provide:
- **2.4 GHz ISM band** coverage (channels 0–125, 1 MHz spacing)
- **PA+LNA variant** with external SMA antenna — up to **+20 dBm TX power** and improved RX sensitivity
- **250 Kbps / 1 Mbps / 2 Mbps** configurable data rates
- **Constant carrier mode** for jamming operations
- **Parallel operation** — 3 radios scan/transmit on different channels simultaneously for maximum coverage
- **Low-level SPI register access** for spectrum analysis (RPD register polling)

### Display: SSD1306 OLED

- **128×64 pixels** monochrome
- **I²C interface** (SDA/SCL) — only 2 wires needed
- **Adjustable brightness** via SSD1306_SETCONTRAST command
- **Custom icon-grid menu system** with 3×2 icon layout, scrollbar, and selection highlight

### Input: 5-Button Navigation

A D-pad style navigation system:
- **UP / DOWN / LEFT / RIGHT** — menu navigation, parameter adjustment, list scrolling
- **SELECT (OK)** — confirm selection, enter/exit modes
- Hardware debouncing with configurable delay (150–500ms)

---

## 🔌 Wiring

### Pin Assignment Table

| Function | ESP32 GPIO | Module Pin |
|----------|-----------|------------|
| **OLED SDA** | GPIO 21 | SSD1306 SDA |
| **OLED SCL** | GPIO 22 | SSD1306 SCL |
| **nRF24 Radio A — CE** | GPIO 5 | CE |
| **nRF24 Radio A — CSN** | GPIO 17 | CSN |
| **nRF24 Radio B — CE** | GPIO 16 | CE |
| **nRF24 Radio B — CSN** | GPIO 4 | CSN |
| **nRF24 Radio C — CE** | GPIO 15 | CE |
| **nRF24 Radio C — CSN** | GPIO 2 | CSN |
| **SPI — SCK** | GPIO 18 | All nRF24 SCK |
| **SPI — MISO** | GPIO 19 | All nRF24 MISO |
| **SPI — MOSI** | GPIO 23 | All nRF24 MOSI |
| **Button UP** | GPIO 26 | Tactile switch → GND |
| **Button SELECT** | GPIO 33 | Tactile switch → GND |
| **Button DOWN** | GPIO 32 | Tactile switch → GND |
| **Button RIGHT** | GPIO 27 | Tactile switch → GND |
| **Button LEFT** | GPIO 25 | Tactile switch → GND |
| **IR Blaster LED** | GPIO 12 | IR LED via 220Ω resistor |
| **Red LED** | GPIO 13 | Red LED via 220Ω resistor |
| **Green LED** | GPIO 14 | Green LED via 220Ω resistor |
| **SD Card CS** | GPIO 5 | MicroSD module CS |

### SPI Bus (Shared)

All three nRF24L01+ modules share the same SPI bus:
```
ESP32 GPIO 18 (SCK)  ──────┬──── nRF24 A SCK
                           ├──── nRF24 B SCK
                           └──── nRF24 C SCK

ESP32 GPIO 19 (MISO) ──────┬──── nRF24 A MISO
                           ├──── nRF24 B MISO
                           └──── nRF24 C MISO

ESP32 GPIO 23 (MOSI) ──────┬──── nRF24 A MOSI
                           ├──── nRF24 B MOSI
                           └──── nRF24 C MOSI
```

Each radio has its own **CE** and **CSN** lines for individual addressing on the shared bus.

### Schematic

![nRFBox Wiring Schematic](Schematic/Screenshot%202026-05-26%20220201.png)

---

## 📦 Installation

### Prerequisites

- **Arduino IDE** 2.x or **PlatformIO**
- **ESP32 Board Package** — Add `https://dl.espressif.com/dl/package_esp32_index.json` to Board Manager URLs
- Select board: **ESP32 Dev Module**

### Required Libraries

Install via Arduino Library Manager:

| Library | Version | Purpose |
|---------|---------|---------|
| `RF24` | ≥ 1.4.0 | nRF24L01+ radio driver |
| `Adafruit_SSD1306` | ≥ 2.5.0 | OLED display driver |
| `Adafruit_GFX` | ≥ 1.11.0 | Graphics primitives |
| `BLE` | Built-in | ESP32 BLE stack |
| `WiFi` | Built-in | ESP32 WiFi stack |
| `SPI` | Built-in | SPI communication |
| `Wire` | Built-in | I²C communication |
| `EEPROM` | Built-in | Persistent storage |
| `SD` | Built-in | SD card access |
| `Update` | Built-in | OTA firmware update |

### Build & Flash

1. Clone this repository:
   ```bash
   git clone https://github.com/YOUR_USERNAME/nRFBox.git
   cd nRFBox
   ```

2. Open `nRFBox.ino` in Arduino IDE

3. Configure board settings:
   - **Board:** ESP32 Dev Module
   - **Upload Speed:** 921600
   - **CPU Frequency:** 240 MHz
   - **Flash Size:** 4MB
   - **Partition Scheme:** Default 4MB with spiffs

4. Click **Upload** ⬆️

---

## 🎮 Usage

### Main Menu Navigation

The main menu displays a **3×2 icon grid** with scrollbar:

```
┌──────────────────────┐
│ nRF-BOX        v2.0  │
│ ────────────────────  │
│  [📡]  [📊]  [📻] ▐ │
│  [💀]  [📶]  [👻] ▐ │
│                       │
│      < Scanner >      │
└──────────────────────┘
```

- **LEFT / RIGHT** — Move selection horizontally
- **UP / DOWN** — Move selection vertically (rows scroll)
- **SELECT** — Enter selected tool
- **SELECT** (inside tool) — Return to main menu

### Quick Start

1. Power on the device via USB or battery
2. Wait for the boot splash screen (3 seconds)
3. Navigate the icon grid to select a tool
4. Press **SELECT** to enter the tool
5. Follow on-screen instructions for each tool
6. Press **SELECT** again to return to the main menu

---

## 🔮 Future Innovations

### v3.0 — Next Generation Hardware

| Innovation | Description |
|-----------|-------------|
| **🖥️ TFT Color Display** | Upgrade from 0.96" OLED to a **1.8" or 2.0" IPS TFT** (ST7789 / ILI9341) for color-coded spectrum visualizations, device-type icons in full color, and richer UI with gradients and animations. |
| **🔋 Integrated Battery + Charging** | Built-in **TP4056 LiPo charging circuit** with battery level indicator on the status bar. USB-C PD support for fast charging. Target: 4+ hours of continuous operation. |
| **📡 CC1101 Sub-GHz Module** | Add a **CC1101 transceiver** for sub-GHz frequency support (300–928 MHz). Enables analysis/replay of garage door remotes, car key fobs, weather stations, TPMS sensors, and LoRa-adjacent protocols. |
| **📟 GPS Module (NEO-6M)** | Integrate GPS for **wardriving** capabilities — log WiFi/BLE device locations to SD card in WiGLE-compatible CSV format. Enable geofenced automated scanning. |
| **🔊 Piezo Buzzer** | Audio feedback for button presses, scan completion alerts, and proximity detection alarms (BLE-based). Morse code output for stealth notifications. |
| **📶 ESP32-S3 Upgrade** | Migrate to **ESP32-S3** for USB-OTG support (direct PC connectivity without UART bridge), improved BLE 5.0 with coded PHY (long range), and additional GPIO for more peripherals. |

### v3.0 — Software Features

| Innovation | Description |
|-----------|-------------|
| **🌐 Web Dashboard** | Built-in **WiFi AP with web server** — stream real-time spectrum data, scan results, and device lists to any browser on a connected device. REST API for remote control. |
| **📝 Packet Logging** | Log all captured packets (WiFi probes, BLE advertisements, deauth frames) to **SD card** with timestamps. Export as PCAP for Wireshark analysis. |
| **🔄 Replay Attacks** | Record and replay captured IR codes, BLE advertisements, and nRF24 packets. Enable automated replay sequences for penetration testing. |
| **🎯 WiFi Probe Tracker** | Passive WiFi probe request monitoring to **track nearby devices** by MAC address. Detect surveillance devices, identify unique visitors, and map device movement patterns. |
| **🤖 Automated Pen-Test Suites** | Pre-programmed attack sequences: BLE enumeration → spoof → jam, WiFi scan → deauth → monitor. One-button execution with detailed logging. |
| **📊 Signal Heatmap** | With GPS integration, create **2D heatmaps** of RF signal strength overlaid on a coordinate grid. Identify dead zones and signal sources. |
| **🔐 WPA Handshake Capture** | Combine deauthentication with **EAPOL handshake capture**. Store handshakes on SD card for offline cracking with hashcat/aircrack-ng. |
| **📡 nRF24 Protocol Sniffer** | Raw packet capture and decoding for common nRF24-based protocols: wireless mice/keyboards (MouseJack), drones, game controllers, and IoT sensors. |

### v4.0 — Advanced Platform

| Innovation | Description |
|-----------|-------------|
| **🧩 Plugin System** | Modular architecture allowing community-developed plugins loaded from SD card. Custom protocol decoders, attack modules, and visualization tools. |
| **🖥️ Custom PCB** | Purpose-designed PCB replacing breadboard/perfboard construction. Includes optimized RF layout, integrated antenna matching, shielding, and compact form factor (credit-card sized). |
| **📱 Companion App** | Bluetooth-connected mobile app (Android/iOS) for rich visualization, remote control, result export, and firmware updates over BLE. |
| **🔗 Mesh Networking** | Multiple nRFBox devices communicating over ESP-NOW for **distributed scanning** — triangulate device positions, coordinated jamming, and wide-area spectrum monitoring. |
| **🧠 ML-Based Detection** | On-device TensorFlow Lite models for **automatic protocol identification** from raw RF captures. Classify unknown signals by modulation, encoding, and packet structure. |
| **🔑 HID Attack Mode** | USB HID emulation (ESP32-S3) for **rubber ducky-style** keystroke injection attacks. Pre-programmed payloads loaded from SD card. |
| **📻 SDR Integration** | Interface with external RTL-SDR dongles via USB-OTG for **wideband spectrum analysis** (24 MHz – 1.8 GHz). Display waterfall plots on TFT screen. |
| **🌡️ Environmental Sensors** | Add BME280 sensor for **RF propagation correlation** — log temperature, humidity, and pressure alongside signal measurements for environmental impact analysis. |

---

## 📁 Project Structure

```
nRFBox/
├── firmware/
│   └── nRFBox/
│       ├── nRFBox.ino      # Main sketch — menu, navigation, boot
│       └── src/
│           ├── core/
│           │   ├── config.h        # Pins, library includes, namespaces
│           │   ├── icon.h          # XBM bitmap UI assets
│           │   ├── led_control.cpp # LED status lights (replaces neopixel.cpp)
│           │   ├── setting.h       # Shared variable declarations (extern)
│           │   └── setting.cpp     # Radio, EEPROM, settings, FW updates
│           └── features/
│               ├── ble_jammer.cpp  # BLE & BT Classic jammer
│               ├── ble_scan.cpp    # BLE device scanner
│               ├── ble_spoofer.cpp # Spoofing 21 BLE device profiles
│               ├── sour_apple.cpp  # Apple Proximity flood attack
│               ├── wifi_scan.cpp   # Active WiFi network scanner
│               ├── wifi_deauther.cpp # WiFi Raw 802.11 frame deauth jammer
│               ├── spectrum_analyzer.cpp # 2.4 GHz spectrum analyzer
│               ├── spectrum_scanner.cpp  # 2.4 GHz RF channels scanner
│               ├── wlan_jammer.cpp # WLAN simultaneous multi-radio jammer
│               ├── proto_kill.cpp  # Hopping protocol-specific broadband jammer
│               ├── ir_blaster.cpp  # IR Blaster (multi-protocol TV power-off)
│               └── lg_ac_remote.cpp # LG Air Conditioner AC remote
├── hardware/
│   ├── images/             # Device photos
│   └── schematic/          # Wiring diagrams and schematics
├── LICENSE                 # MIT License
└── README.md               # This file
```

---

## ⚠️ Disclaimer

> **This project is intended for authorized security research and educational purposes only.**
>
> Jamming wireless signals is **illegal** in most jurisdictions. WiFi deauthentication attacks, BLE flooding, and RF interference may violate local telecommunications laws (e.g., FCC Part 15 in the US, ETSI EN 300 328 in the EU).
>
> **Always obtain proper authorization** before testing on networks or devices you do not own. The authors are not responsible for any misuse of this tool.

---

## 📄 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.

---

## 🙏 Credits

- **CiferTech** — Original nRFBox concept and design
- Built with ❤️ using ESP32 + nRF24L01 + Arduino

---

<p align="center">
  <b>⭐ Star this repo if you find it useful! ⭐</b>
</p>
