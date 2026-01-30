# Arduino Circuit Diagram

## Pin Connections

### PN532 NFC/RFID Module (SPI Interface)

| PN532 Pin | Arduino Pin | Notes |
|-----------|-------------|-------|
| VCC | 5V | Power supply (3.3V also works) |
| GND | GND | Ground |
| SCK | Pin 13 | SPI Clock |
| MISO | Pin 12 | SPI MISO (Master In Slave Out) |
| MOSI | Pin 11 | SPI MOSI (Master Out Slave In) |
| SS/SDA | Pin 10 | Chip Select (can be changed) |
| RST | - | Not connected (optional) |

### Relay Module (for Solenoid Lock)

| Relay Pin | Arduino Pin | Notes |
|-----------|-------------|-------|
| VCC | 5V | Power supply |
| GND | GND | Ground |
| IN/Signal | Pin 7 | Relay control |
| NO | Solenoid + | Normally Open contact |
| COM | 12V + | Common (12V power) |
| NC | - | Not used |

### Status LEDs

| LED | Arduino Pin | Notes |
|-----|-------------|-------|
| Green LED (Anode) | Pin 8 | Through 220Ω resistor |
| Green LED (Cathode) | GND | |
| Red LED (Anode) | Pin 9 | Through 220Ω resistor |
| Red LED (Cathode) | GND | |

### Buzzer

| Buzzer | Arduino Pin | Notes |
|--------|-------------|-------|
| Buzzer + | Pin 6 | Active buzzer |
| Buzzer - | GND | |

## Complete Wiring Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                    ARDUINO UNO/NANO                              │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│   ┌─────────────┐                              ┌─────────────┐  │
│   │             │                              │             │  │
│   │   PN532     │                              │   RELAY     │  │
│   │   Module    │                              │   Module    │  │
│   │             │                              │             │  │
│   │ VCC ────────┼──────────────────┐           │ VCC ────────┼── 5V  │
│   │ GND ────────┼──────────────────┤           │ GND ────────┼── GND │
│   │ SCK ────────┼── Pin 13         │           │ IN ─────────┼── Pin 7│
│   │ MISO ───────┼── Pin 12         │           │             │       │
│   │ MOSI ───────┼── Pin 11         │           │ COM ────────┼── 12V+│
│   │ SS ─────────┼── Pin 10         │           │ NO ─────────┼──┬──┘
│   │             │                  │           │ NC ─ ─ ─ ─ ─┼──┤    │
│   └─────────────┘                  │           └─────────────┘  │    │
│                                    │                            │    │
│   ┌─────────────┐                  │                            │    │
│   │   BUZZER    │                  │                            │    │
│   │             │                  │                            │    │
│   │ + ──────────┼── Pin 6          │                            │    │
│   │ - ──────────┼── GND            │                            │    │
│   └─────────────┘                  │                            │    │
│                                    │                            │    │
│   ┌─────────────┐                  │                            │    │
│   │  GREEN LED  │                  │                            │    │
│   │             │                  │                            │    │
│   │ + ──────────┼── Pin 8 ───220Ω──┼────────────────────────────┘    │
│   │ - ──────────┼── GND            │                                 │
│   └─────────────┘                  │                                 │
│                                    │                                 │
│   ┌─────────────┐                  │                                 │
│   │   RED LED   │                  │                                 │
│   │             │                  │                                 │
│   │ + ──────────┼── Pin 9 ───220Ω──┼────────────────────────────────┘
│   │ - ──────────┼── GND
│   └─────────────┘
│
└─────────────────────────────────────────────────────────────────┘

                    ┌─────────────────┐
                    │   SOLENOID      │
                    │   LOCK (12V)    │
                    │                 │
                    │  + ─────────────┼── From Relay NO
                    │  - ─────────────┼── GND (12V)
                    └─────────────────┘
```

## Power Supply Considerations

### Option 1: Separate Power Supply (Recommended)
```
12V Power Supply ──┬── Solenoid Lock
                   │
                   ├── 5V Regulator ─── Arduino 5V
                   │                   Arduino GND
                   │
                   └── Relay Module VCC
```

### Option 2: USB Power for Arduino
```
USB Power ─── Arduino ─── 5V ── Relay VCC
             GND ─────── GND ── Relay GND
             
12V Power Supply ── Solenoid
                   ── Relay COM
```

## Important Notes

1. **SPI Pins**: The Arduino's hardware SPI pins are fixed (SCK=13, MISO=12, MOSI=11). Only the SS pin can be changed.

2. **Relay Module**: Most relay modules are active-LOW, meaning the relay turns ON when the input is LOW. Check your relay module's datasheet.

3. **Solenoid Lock**: Never connect the solenoid directly to Arduino pins. Always use a relay module.

4. **Current Draw**: The solenoid may draw 500mA-1A when activated. Make sure your power supply can handle it.

5. **Flyback Diode**: If building a custom circuit, add a diode across the solenoid terminals to protect against voltage spikes.

## Troubleshooting

| Problem | Solution |
|---------|----------|
| PN532 not detected | Check SPI connections; verify SS pin is correct |
| Card not reading | Move card slowly; check antenna orientation |
| Relay not switching | Verify control pin; check if relay is active-LOW |
| Arduino resets | Power supply insufficient for solenoid current |
| Intermittent readings | Add capacitors near PN532 VCC/GND |
