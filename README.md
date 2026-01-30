# RFID/NFC Door Lock

A secure and convenient access solution for homes, hostels, or offices. This system allows you to unlock a door using an RFID card or a tap from your NFC-enabled phone, with an admin page for managing access.

## 🌟 Features

### Core Features
- **RFID/NFC Access**: Works with MIFARE Classic, Ultralight, and DESFire cards
- **Multiple Card Storage**: Store up to 50 unique cards (ESP32) or 20 cards (Arduino)
- **Auto-Lock**: Door automatically relocks after configurable duration
- **Visual/Audio Feedback**: LEDs and buzzer indicate access status

### ESP32 Version (Advanced)
- **WiFi Connectivity**: Remote monitoring and cloud integration
- **Web Admin Panel**: Responsive interface for card management
- **REST API**: Programmatic access for integration
- **MQTT Integration**: Works with Home Assistant and other smart home systems
- **SPIFFS Storage**: Card database persists through power cycles
- **Telegram Notifications**: Instant alerts on access events (optional)

### Arduino Version (Basic)
- **Serial Commands**: Simple command-line control
- **LED Indicators**: Visual feedback for access events
- **Buzzer Alerts**: Audio notifications
- **EEPROM Storage**: Card database persists through power cycles

## 📦 Hardware Requirements

### Common Components
| Component | Quantity | Notes |
|-----------|----------|-------|
| PN532 NFC/RFID Module | 1 | SPI interface |
| Relay Module (5V) | 1 | Single channel |
| Solenoid Lock (12V) | 1 | Fail-safe type |
| Jumper Wires | 20+ | Male-female recommended |
| Breadboard/PCB | 1 | For prototyping |
| 12V Power Supply | 1 | 2A minimum |
| 5V Regulator (7805) | 1 | With heat sink |

### For Arduino Version
| Component | Quantity | Notes |
|-----------|----------|-------|
| Arduino Uno/Nano/Mega | 1 | Any Arduino board |
| Green LED | 1 | 5mm with 220Ω resistor |
| Red LED | 1 | 5mm with 220Ω resistor |
| Buzzer | 1 | Active type |
| 10μF Capacitor | 2 | For regulator |

### For ESP32 Version
| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32 DevKit V1 | 1 | Any ESP32 board |
| Green LED | 1 | 5mm with 220Ω resistor |
| Red LED | 1 | 5mm with 220Ω resistor |
| Buzzer | 1 | Active type |
| (Optional) OLED Display | 1 | SSD1306 128x64 |

## 🔧 Installation

### Prerequisites

1. **Install Arduino IDE** (https://www.arduino.cc/en/software)
2. **Install ESP32 Board Support** (for ESP32 version):
   - File → Preferences → Additional Boards Manager URLs:
     ```
     https://espressif.github.io/arduino-esp32/package_esp32_index.json
     ```
   - Tools → Board → Boards Manager → Search "ESP32" → Install

3. **Install Required Libraries**:
   - Sketch → Include Library → Manage Libraries
   - Install the following:
     - `PN532` by elechouse
     - `ArduinoJson` (ESP32 only)
     - `PubSubClient` (ESP32 only)

### Uploading the Code

#### Arduino Version
1. Connect Arduino to computer via USB
2. Open `src/Arduino/rfid-nfc-door-lock.ino`
3. Select your board: Tools → Board → Arduino Uno/Nano/Mega
4. Select correct port: Tools → Port
5. Click Upload (Ctrl+U)

#### ESP32 Version
1. Connect ESP32 to computer via USB
2. Open `src/ESP/main.cpp` (in PlatformIO) or Arduino IDE
3. Edit WiFi credentials (replace `YOUR_WIFI_SSID` and `YOUR_WIFI_PASSWORD`)
4. (Optional) Edit MQTT and Telegram credentials
5. Select board: Tools → Board → ESP32 Dev Module
6. Select port: Tools → Port
7. Click Upload

## 📡 Pin Connections

### Arduino Version
```
PN532 Module:   SCK → Pin 13, MISO → Pin 12, MOSI → Pin 11, SS → Pin 10
Relay:          Signal → Pin 7
Green LED:      → Pin 8 (through 220Ω resistor)
Red LED:        → Pin 9 (through 220Ω resistor)
Buzzer:         → Pin 6
```

### ESP32 Version
```
PN532 Module:   SCK → GPIO 18, MISO → GPIO 19, MOSI → GPIO 23, SS → GPIO 5
Relay:          Signal → GPIO 13
Green LED:      → GPIO 12 (through 220Ω resistor)
Red LED:        → GPIO 14 (through 220Ω resistor)
Buzzer:         → GPIO 27
OLED (optional): SDA → GPIO 21, SCL → GPIO 22
```

## 📱 Usage

### Arduino Version - Serial Commands

Open Serial Monitor (115200 baud) and use these commands:

| Command | Action |
|---------|--------|
| `e` | Enter enrollment mode |
| `x` | Exit enrollment mode |
| `l` | List enrolled cards |
| `d` | Delete all cards |
| `u` | Unlock door manually |
| `k` | Lock door manually |
| `s` | Show system status |

### Enrolling a Card (Arduino)

1. Send `e` command to enter enrollment mode
2. Place card on PN532 module
3. Card UID will be displayed and stored
4. Send `x` to exit enrollment mode

### ESP32 Version - Web Admin Panel

1. Find ESP32 IP address in Serial Monitor
2. Open browser to `http://<ESP32_IP>`
3. Default password: `admin123`

### Adding a Card (ESP32)

1. Open web admin panel
2. Enter Card UID (format: `04:A2:5B:C3:21`)
3. Enter admin password
4. Click "Add Card"

## ☁️ Cloud Setup (ESP32)

### MQTT (Home Assistant)

1. Update `mqqtt_server` in main.cpp with your broker IP
2. Set `MQTT_ENABLED` to `true`
3. Publish topics:
   - `home/door/lock`: Door status
   - `home/door/access`: Access events
4. Subscribe to `home/door/command` for unlock/lock commands

### Telegram Notifications

1. Create bot via @BotFather on Telegram
2. Get bot token and chat ID
3. Set `TELEGRAM_ENABLED` to `true`
4. Update credentials in main.cpp

## 📡 API Documentation (ESP32)

### REST API Endpoints

```
GET /           - Admin panel HTML
GET /api        - JSON system status
GET /add        - Add card
GET /delete     - Delete card(s)
GET /status     - Authenticated status
GET /settings   - Update settings
```

### Example Response (GET /api)
```json
{
  "status": "ok",
  "wifi": true,
  "enrolled": 5,
  "capacity": 50,
  "doorLocked": true,
  "mode": "access",
  "lastCard": "04:A2:5B:C3:21"
}
```

## 🔒 Security Considerations

1. **Change default admin password** before production use
2. **Use HTTPS** for web panel (requires SSL certificate)
3. **Limit network access** to trusted users only
4. **Regularly backup** card database
5. **Physical security**: Protect the ESP32/Arduino from tampering

## 🛠️ Troubleshooting

| Problem | Solution |
|---------|----------|
| PN532 not detected | Check SPI connections; verify SS pin |
| Card not reading | Move card slowly; check antenna orientation |
| Relay not switching | Verify control pin; check relay polarity |
| WiFi connection fails | Verify SSID and password |
| MQTT not connecting | Check broker IP and port |
| Admin panel inaccessible | Verify IP address and network |
| Cards not persisting | Check EEPROM/SPIFFS initialization |

## 📁 Project Structure

```
rfid-nfc-door-lock/
├── README.md
├── TODO.md
├── platformio.ini
├── src/
│   ├── Arduino/
│   │   └── rfid-nfc-door-lock.ino
│   └── ESP/
│       └── main.cpp
└── docs/
    ├── Arduino/
    │   └── circuit-diagram.md
    └── ESP/
        ├── circuit-diagram.md
        ├── admin-panel.md
        └── api.md
```

## 📝 License

This project is open source and available under the MIT License.

## 🙏 Credits

- [elechouse](https://github.com/elechouse) for PN532 library
- [Arduino](https://www.arduino.cc/) for development platform
- [Espressif](https://www.espressif.com/) for ESP32

---

**Created with ❤️ for secure access control**

