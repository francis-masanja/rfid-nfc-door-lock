# ESP32 Circuit Diagram

## Pin Connections

### PN532 NFC/RFID Module (HSPI Interface)

| PN532 Pin | ESP32 Pin | Notes |
|-----------|-----------|-------|
| VCC | 3.3V or 5V | Module accepts both |
| GND | GND | Ground |
| SCK | GPIO 18 | HSPI Clock |
| MISO | GPIO 19 | HSPI MISO |
| MOSI | GPIO 23 | HSPI MOSI |
| SS/SDA | GPIO 5 | Chip Select |
| RST | - | Not connected (optional) |

### Relay Module (for Solenoid Lock)

| Relay Pin | ESP32 Pin | Notes |
|-----------|-----------|-------|
| VCC | 5V | Power supply |
| GND | GND | Ground |
| IN/Signal | GPIO 13 | Relay control |

### Status Indicators

| Component | ESP32 Pin | Notes |
|-----------|-----------|-------|
| Green LED | GPIO 12 | Through 220Ω resistor |
| Red LED | GPIO 14 | Through 220Ω resistor |
| Buzzer | GPIO 27 | Active buzzer |

### Optional: I2C OLED Display (SSD1306)

| Display Pin | ESP32 Pin | Notes |
|-------------|-----------|-------|
| VCC | 3.3V or 5V | |
| GND | GND | |
| SDA | GPIO 21 | I2C SDA |
| SCL | GPIO 22 | I2C SCL |

## Complete Wiring Diagram

```
┌─────────────────────────────────────────────────────────────────────┐
│                         ESP32 DEV KIT V1                             │
├─────────────────────────────────────────────────────────────────────┤
│                                                                     │
│   ESP32 Pinout (Top View)                                           │
│                                                                     │
│    3V3 ─────┬──────────────────┐                                    │
│    GND ─────┼──────────────────┤                                    │
│    GPIO 23 ─┼── MOSI ──────────┼──┐                                 │
│    GPIO 19 ─┼── MISO ──────────┼──│ HSPI                            │
│    GPIO 18 ─┼── SCK ───────────┼──┘                                 │
│    GPIO 5  ─┼── SS ────────────┼────────────────────────────────┐  │
│    GPIO 4  ─┼── (optional)     │                                 │  │
│    GPIO 0  ─┼── (boot mode)    │                                 │  │
│    GPIO 2  ─┼── (LED)          │                                 │  │
│    GPIO 14 ─┼── Red LED ─220Ω──┼────────────────────────────────┘  │
│    GPIO 12 ─┼── Green LED ─220Ω┼───────────────────────────────────┐│
│    GPIO 13 ─┼── Relay IN ──────┼──────────────────────────────────┐│
│    GPIO 27 ─┼── Buzzer ────────┼─────────────────────────────────┐│
│    GPIO 26 ─┼── (optional)     │                                 ││
│    GPIO 25 ─┼── (optional)     │                                 ││
│    GPIO 33 ─┼── (input only)   │                                 ││
│    GPIO 32 ─┼── (optional)     │                                 ││
│    GPIO 21 ─┼── SDA (I2C) ─────┼─────────────────────────────────┐│
│    GPIO 22 ─┼── SCL (I2C) ─────┼──────────────────────────────────┘│
│    EN ──────┼── 10KΩ ─── 3V3 ──┤ (enable with pull-up)            │
│                                                                     │
└─────────────────────────────────────────────────────────────────────┘

                           ┌─────────────────┐
                           │     PN532       │
                           │   NFC Module    │
                           │                 │
    ESP32 GPIO 5 ──────────┤ SS              │
    ESP32 GPIO 18 ─────────┤ SCK             │
    ESP32 GPIO 19 ─────────┤ MISO            │
    ESP32 GPIO 23 ─────────┤ MOSI            │
    ESP32 3.3V or 5V ──────┤ VCC             │
    ESP32 GND ─────────────┤ GND             │
                           └─────────────────┘

                           ┌─────────────────┐
                           │    RELAY        │
                           │    Module       │
    ESP32 GPIO 13 ─────────┤ IN              │
    ESP32 5V ──────────────┤ VCC             │
    ESP32 GND ─────────────┤ GND             │
                           ├──────── COM ────┼── 12V Power +
    Solenoid + ────────────┤ NO              │
    Solenoid - ────────────┤ GND             │
                           └─────────────────┘

                           ┌─────────────────┐
                           │   SOLENOID      │
                           │   LOCK (12V)    │
                           │                 │
    From Relay NO ─────────┤ +               │
    12V GND ───────────────┤ -               │
                           └─────────────────┘

    ESP32 GPIO 12 ───220Ω───┬── Green LED ──┬── GND
    ESP32 GPIO 14 ───220Ω───┴── Red LED ───┬── GND
    ESP32 GPIO 27 ────────────────────────┴── Buzzer ──┬── GND
```

## Power Supply Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                    POWER DISTRIBUTION                           │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│   12V Power Supply                                              │
│        │                                                       │
│        ├──── Solenoid Lock +                                   │
│        │                                                       │
│        ├── 5V Regulator (7805) ─── ESP32 Vin                   │
│        │         │                     ESP32 GND               │
│        │         ├──── Relay Module VCC                        │
│        │         │                                             │
│        │         └──── PN532 VCC (if using 5V)                 │
│        │                                                       │
│        └──── Relay COM                                         │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘

Regulator Connection:
    12V IN ───┬── 7805 IN
              │
             10μF ─── GND
              │
    5V OUT ───┴── 7805 OUT ─── ESP32 Vin
              │
             10μF ─── GND
```

## I2C OLED Display (Optional)

```
    SSD1306 OLED          ESP32
    ┌─────────┐          ┌──────┐
    │         │          │      │
    │  VCC ───┼──────────┼─ 3.3V│
    │  GND ───┼──────────┼─ GND │
    │  SDA ───┼──────────┼─ GPIO 21
    │  SCL ───┼──────────┼─ GPIO 22
    │         │          │      │
    └─────────┘          └──────┘
```

## Important Notes

1. **HSPI vsPI**: ESP VS32 has two SPI peripherals. VSPI is used for SD card by default, so we use HSPI for the PN532 module.

2. **GPIO 12 (MTDI)**: This pin has a strapping function affecting voltage at boot. May cause issues if pulled HIGH. Using it for LED is usually fine.

3. **GPIO 0, 2, 12, 15**: These pins affect boot mode. Avoid using them for outputs if possible.

4. **Relay Control**: Most relay modules are active-LOW. The code handles this with `digitalWrite(RELAY_PIN, HIGH)` to unlock.

5. **Power Supply**: The ESP32 can power the PN532 directly from 3.3V, but some modules work better with 5V. Check your module's specifications.

## Troubleshooting

| Problem | Solution |
|---------|----------|
| PN532 not detected | Check HSPI pin connections; verify SS pin (GPIO 5) |
| WiFi not connecting | Check power supply; ESP32 needs stable 3.3V |
| Relay not working | Verify control pin; many relays are active-LOW |
| MQTT disconnects | Check WiFi signal strength; increase keepalive |
| System resets randomly | Power supply insufficient; add capacitors |

## Bill of Materials

| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32 DevKit V1 | 1 | Any ESP32 board |
| PN532 NFC Module | 1 | SPI interface |
| 5V Relay Module | 1 | Single channel |
| Solenoid Lock | 1 | 12V,fail-safe |
| 12V Power Supply | 1 | 2A minimum |
| 5V Regulator (7805) | 1 | With heatsink |
| Green LED | 1 | 5mm |
| Red LED | 1 | 5mm |
| Buzzer | 1 | Active type |
| Resistors | 3 | 220Ω (LEDs) |
| Jumper wires | 20+ | Male-female |
| Breadboard/PCB | 1 | For prototyping |
