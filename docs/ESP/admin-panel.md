# Admin Panel Documentation

## Overview

The ESP32 version of the RFID/NFC Door Lock includes a responsive web-based admin panel for managing users, viewing system status, and configuring settings.

## Accessing the Admin Panel

1. Connect the ESP32 to your WiFi network
2. Open the Serial Monitor (115200 baud) to find the IP address
3. Open a web browser and navigate to `http://<ESP32_IP_ADDRESS>`

**Default Admin Password:** `admin123`

## Features

### Dashboard
- WiFi Status: Connection status
- Door Status: Locked or Unlocked
- Enrolled Cards: Number of cards stored
- Operation Mode: Access Control or Monitor Only

### Card Management

#### Adding a Card
1. Enter the Card UID (e.g., `04:A2:5B:C3:21`)
2. Enter the admin password
3. Click "Add Card"

#### Deleting a Card
1. Enter the Card UID to delete (leave empty to delete all)
2. Enter the admin password
3. Click "Delete Card(s)"

### Settings

#### Operation Modes
- **Access Control**: Door unlocks with authorized card
- **Monitor Only**: Events logged, door stays locked

## Security

1. Change default password before production use
2. Admin panel is not encrypted (HTTP)
3. Restrict network access to trusted devices

## Troubleshooting

| Problem | Solution |
|---------|----------|
| Panel not loading | Check same network as ESP32 |
| Password rejected | Default: admin123 |


