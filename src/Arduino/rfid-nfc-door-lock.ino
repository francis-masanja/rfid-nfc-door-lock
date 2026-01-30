/**
 * RFID/NFC Door Lock - Arduino Version
 * 
 * A secure and convenient access solution for homes, hostels, or offices.
 * This system allows you to unlock a door using an RFID card or NFC tag.
 * 
 * Hardware:
 * - Arduino Uno, Nano, or Mega 2560
 * - PN532 NFC/RFID module (SPI interface)
 * - Relay module (5V) for solenoid lock control
 * - LED indicators (Green = Access Granted, Red = Access Denied)
 * - Buzzer (for audio feedback)
 * 
 * Connections:
 * - PN532 Module (SPI):
 *   - SCK  → Arduino Pin 13
 *   - MISO → Arduino Pin 12
 *   - MOSI → Arduino Pin 11
 *   - SS   → Arduino Pin 10
 *   - VCC  → 5V, GND → GND
 * - Relay Module: Signal → Pin 7, VCC → 5V, GND → GND
 * - Green LED: → Pin 8
 * - Red LED: → Pin 9
 * - Buzzer: → Pin 6
 * 
 * Libraries Required:
 * - PN532.h (https://github.com/elechouse/PN532)
 * - PN532_SPI.h (https://github.com/elechouse/PN532)
 * - SPI.h (built-in)
 * 
 * Installation:
 * 1. Open Arduino IDE
 * 2. Go to Sketch > Include Library > Manage Libraries
 * 3. Search for and install "PN532" by elechouse
 * 4. Upload this sketch to your Arduino board
 */

// ============================================================================
// CONFIGURATION - EDIT THESE VALUES
// ============================================================================

// Pin Configuration
#define PN532_SS_PIN 10      // SPI Chip Select for PN532
#define RELAY_PIN 7          // Relay control pin
#define GREEN_LED_PIN 8      // Green LED pin (access granted)
#define RED_LED_PIN 9        // Red LED pin (access denied)
#define BUZZER_PIN 6         // Buzzer pin

// System Configuration
#define UNLOCK_DURATION 3000 // milliseconds to keep lock open
#define MAX_CARDS 20         // Maximum number of cards to store

// ============================================================================
// INCLUDES
// ============================================================================

#include <SPI.h>           // SPI communication library
#include <PN532_SPI.h>     // PN532 SPI interface
#include <PN532.h>         // PN532 core library
#include <EEPROM.h>        // EEPROM for card storage

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================

// Create SPI interface for PN532
// Using hardware SPI with specified SS pin
PN532_SPI pn532spi(SPI, PN532_SS_PIN);

// Create PN532 object
PN532 nfc(pn532spi);

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

// Timing variables
unsigned long unlockTime = 0;   // When the lock was last unlocked
unsigned long lastActivity = 0; // Last activity timestamp

// System state
bool systemArmed = true;        // System starts in armed state
bool doorLocked = true;         // Door lock status
int enrolledCount = 0;          // Number of enrolled cards
String lastCardUID = "";        // Last detected card UID

// Card storage (using EEPROM)
#define EEPROM_START 0          // Starting address in EEPROM
#define CARD_SIZE 7             // 4 bytes UID + 1 byte flags (max 7 bytes)

// Operation modes
#define MODE_STANDALONE 0       // Standalone mode
#define MODE_MASTER 1           // Master card enrollment mode
int currentMode = MODE_STANDALONE;

// ============================================================================
// FUNCTION PROTOTYPES
// ============================================================================

void initializeHardware();
void initializePN532();
void readCard();
bool isCardEnrolled(uint8_t* uid, uint8_t uidLength);
void enrollCard(uint8_t* uid, uint8_t uidLength);
void deleteAllCards();
void unlockDoor();
void lockDoor();
void playSound(int frequency, int duration);
void blinkLED(int pin, int times);
void printToSerial(const char* message);
void printCardUID(uint8_t* uid, uint8_t length);
void handleSerialCommand();
void processAccess(uint8_t* uid, uint8_t length);
bool compareUID(uint8_t* uid1, uint8_t len1, uint8_t* uid2, uint8_t len2);

// ============================================================================
// SETUP FUNCTION - Runs once at startup
// ============================================================================

void setup() {
  // Initialize Serial Monitor for debugging
  Serial.begin(115200);
  
  // Wait for Serial Monitor to open (optional, for debugging)
  // Remove this delay in production for faster (!Serial && millis() <  startup
  while3000) {
    // Wait up to 3 seconds for Serial Monitor connection
  }
  
  Serial.println("\n===========================================");
  Serial.println("  RFID/NFC Door Lock - Arduino");
  Serial.println("===========================================\n");

  // Initialize hardware components
  initializeHardware();
  
  // Initialize PN532 NFC module
  initializePN532();
  
  // Load enrolled cards count from EEPROM
  enrolledCount = EEPROM.read(EEPROM_START);
  if (enrolledCount > MAX_CARDS) {
    enrolledCount = 0;
    EEPROM.write(EEPROM_START, 0);
  }
  
  Serial.println("\n===========================================");
  Serial.println("  Setup Complete - System Ready!");
  Serial.println("===========================================");
  Serial.println("\nAvailable Commands:");
  Serial.println("  'e' - Enter enrollment mode");
  Serial.println("  'x' - Exit enrollment mode");
  Serial.println("  'l' - List enrolled cards");
  Serial.println("  'd' - Delete all cards");
  Serial.println("  'u' - Unlock door manually");
  Serial.println("  'k' - Lock door manually");
  Serial.println("  's' - Show system status");
  Serial.println("===========================================\n");
}

// ============================================================================
// MAIN LOOP - Runs continuously
// ============================================================================

void loop() {
  // Get current time
  unsigned long currentMillis = millis();
  
  // Process Serial commands (for testing and enrollment)
  if (Serial.available() > 0) {
    handleSerialCommand();
  }
  
  // Auto-lock the door after timeout
  if (!doorLocked && (currentMillis - unlockTime >= UNLOCK_DURATION)) {
    lockDoor();
  }
  
  // Read NFC/RFID cards
  readCard();
  
  // Small delay to reduce CPU usage
  delay(50);
}

// ============================================================================
// Hardware Initialization
// ============================================================================

void initializeHardware() {
  Serial.println("[INFO] Initializing hardware...");
  
  // Configure output pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Set initial pin states
  digitalWrite(RELAY_PIN, LOW);    // Relay LOW = locked (active-low relay)
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  
  // Initialize SPI communication
  SPI.begin();
  Serial.println("     SPI bus initialized");
  
  Serial.println("[OK] All hardware initialized");
  Serial.println("     Relay Pin: 7");
  Serial.println("     Green LED: 8");
  Serial.println("     Red LED: 9");
  Serial.println("     Buzzer: 6");
  Serial.println("     PN532 SS: 10");
  Serial.println("     SCK: 13, MISO: 12, MOSI: 11");
}

// ============================================================================
// PN532 NFC Module Initialization
// ============================================================================

void initializePN532() {
  Serial.println("\n[INFO] Initializing PN532 NFC module...");
  
  // Initialize the PN532 object
  nfc.begin();
  
  // Check if PN532 is connected and responding
  uint32_t versiondata = nfc.getFirmwareVersion();
  
  if (versiondata) {
    Serial.println("[OK] PN532 module found!");
    Serial.print("     Firmware Version: ");
    Serial.print((versiondata >> 24) & 0xFF, HEX);
    Serial.print(".");
    Serial.print((versiondata >> 16) & 0xFF, HEX);
    Serial.print(".");
    Serial.print((versiondata >> 8) & 0xFF, HEX);
    Serial.println("");
    
    // Print supported tags
    Serial.print("     Supports: ");
    if (versiondata & 0x01) Serial.print("MIFARE Ultralight ");
    if (versiondata & 0x02) Serial.print("MIFARE Classic ");
    if (versiondata & 0x04) Serial.print("MIFARE DESFire ");
    Serial.println("");
    
    // Configure the module to read RFID tags
    nfc.SAMConfig();
    Serial.println("[OK] PN532 configured for card reading");
  } else {
    Serial.println("[ERROR] PN532 module not found!");
    Serial.println("     Check wiring connections:");
    Serial.println("     - VCC → 5V");
    Serial.println("     - GND → GND");
    Serial.println("     - SCK → Pin 13");
    Serial.println("     - MISO → Pin 12");
    Serial.println("     - MOSI → Pin 11");
    Serial.println("     - SS → Pin 10");
    
    // Continue running but warn user
    Serial.println("[WARNING] System running in limited mode");
  }
}

// ============================================================================
// Card Reading
// ============================================================================

void readCard() {
  uint8_t success;
  uint8_t uid[7];        // UID can be 4, 5, 6, or 7 bytes
  uint8_t uidLength;     // Length of the UID
  
  // Wait for a card to be present
  // The readPassiveTargetID function returns true when a card is found
  success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength);
  
  if (success) {
    // Card detected!
    Serial.println("\n===========================================");
    Serial.println("[CARD DETECTED]");
    Serial.print("     UID: ");
    printCardUID(uid, uidLength);
    Serial.print("     Length: ");
    Serial.print(uidLength);
    Serial.println(" bytes");
    Serial.println("===========================================");
    
    // Play detection sound
    playSound(600, 50);
    
    // Process based on current mode
    if (currentMode == MODE_MASTER) {
      // Enroll the card
      enrollCard(uid, uidLength);
    } else {
      // Normal operation - check if card is enrolled
      if (isCardEnrolled(uid, uidLength)) {
        // Access granted
        processAccess(uid, uidLength);
        unlockDoor();
      } else {
        // Access denied - unknown card
        Serial.println("[DENIED] Unknown card");
        playSound(400, 300);  // Error tone
        blinkLED(RED_LED_PIN, 3);
        
        // Brief delay to prevent multiple triggers
        delay(2000);
      }
    }
  }
}

// ============================================================================
// Card Enrollment
// ============================================================================

bool isCardEnrolled(uint8_t* uid, uint8_t uidLength) {
  // Check if the card is already enrolled
  // Stored format: [count][uid1][uid2]...[uidN]
  
  if (enrolledCount == 0) return false;
  
  // Start reading from after the count byte
  int address = 1;
  
  for (int i = 0; i < enrolledCount; i++) {
    // Read stored UID length
    uint8_t storedLength = EEPROM.read(address);
    
    // Check if lengths match
    if (storedLength == uidLength) {
      address++;
      
      // Compare UIDs
      bool match = true;
      for (uint8_t j = 0; j < uidLength; j++) {
        if (EEPROM.read(address + j) != uid[j]) {
          match = false;
          break;
        }
      }
      
      if (match) {
        return true;
      }
      
      address += uidLength;
    } else {
      // Skip this entry
      address += storedLength + 1;
    }
  }
  
  return false;
}

void enrollCard(uint8_t* uid, uint8_t uidLength) {
  // Check if already enrolled
  if (isCardEnrolled(uid, uidLength)) {
    Serial.println("[INFO] Card already enrolled");
    playSound(400, 200);
    return;
  }
  
  // Check if database is full
  if (enrolledCount >= MAX_CARDS) {
    Serial.println("[ERROR] Card database is full!");
    Serial.print("     Maximum cards: ");
    Serial.println(MAX_CARDS);
    playSound(300, 500);
    return;
  }
  
  // Store the card
  int address = 1;
  
  // Skip existing entries
  for (int i = 0; i < enrolledCount; i++) {
    address += EEPROM.read(address) + 1;
  }
  
  // Write UID length
  EEPROM.write(address, uidLength);
  address++;
  
  // Write UID bytes
  for (uint8_t i = 0; i < uidLength; i++) {
    EEPROM.write(address + i, uid[i]);
  }
  
  // Increment count
  enrolledCount++;
  EEPROM.write(EEPROM_START, enrolledCount);
  
  Serial.println("[OK] Card enrolled successfully!");
  Serial.print("     Total cards: ");
  Serial.println(enrolledCount);
  Serial.print("     UID: ");
  printCardUID(uid, uidLength);
  
  playSound(800, 200);  // Success tone
  blinkLED(GREEN_LED_PIN, 2);
  
  // Brief delay before accepting next card
  delay(1000);
}

void deleteAllCards() {
  // Clear all enrolled cards
  for (int i = 0; i <= EEPROM_START + (MAX_CARDS * CARD_SIZE); i++) {
    EEPROM.write(i, 0);
  }
  
  enrolledCount = 0;
  Serial.println("[OK] All cards deleted");
  Serial.println("     Database cleared");
}

// ============================================================================
// Door Lock Control
// ============================================================================

void unlockDoor() {
  if (!doorLocked) return;  // Already unlocked
  
  Serial.println("[INFO] Unlocking door...");
  
  // Activate relay (HIGH = unlock for active-high relay)
  digitalWrite(RELAY_PIN, HIGH);
  doorLocked = false;
  unlockTime = millis();
  
  // Visual and audio feedback
  playSound(700, 100);  // Unlock tone
  blinkLED(GREEN_LED_PIN, 1);
  
  Serial.println("[OK] Door unlocked");
}

void lockDoor() {
  if (doorLocked) return;  // Already locked
  
  Serial.println("[INFO] Locking door...");
  
  // Deactivate relay
  digitalWrite(RELAY_PIN, LOW);
  doorLocked = true;
  
  // Visual feedback
  blinkLED(GREEN_LED_PIN, 1);
  
  Serial.println("[OK] Door locked");
}

// ============================================================================
// Access Processing
// ============================================================================

void processAccess(uint8_t* uid, uint8_t length) {
  // Record access event
  lastCardUID = "";
  for (uint8_t i = 0; i < length; i++) {
    if (uid[i] < 0x10) lastCardUID += "0";
    lastCardUID += String(uid[i], HEX);
    if (i < length - 1) lastCardUID += ":";
  }
  lastActivity = millis();
  
  Serial.println("\n===========================================");
  Serial.println("         ACCESS GRANTED");
  Serial.println("===========================================");
  Serial.print("Card UID:  ");
  Serial.println(lastCardUID);
  Serial.print("Time:      ");
  
  // Print timestamp
  unsigned long seconds = millis() / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  Serial.printf("%02lu:%02lu:%02lu\n", hours % 24, minutes % 60, seconds % 60);
  
  Serial.println("===========================================");
}

// ============================================================================
// Sound and LED Functions
// ============================================================================

void playSound(int frequency, int duration) {
  // Generate tone on buzzer
  tone(BUZZER_PIN, frequency, duration);
  delay(duration + 50);
}

void blinkLED(int pin, int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(pin, HIGH);
    delay(150);
    digitalWrite(pin, LOW);
    delay(100);
  }
}

// ============================================================================
// Serial Command Handler
// ============================================================================

void handleSerialCommand() {
  char command = Serial.read();
  
  // Clear any remaining characters in buffer
  while (Serial.available() > 0) {
    Serial.read();
  }
  
  switch (command) {
    case 'e':  // Enter enrollment mode
    case 'E':
      Serial.println("\n--- ENROLLMENT MODE ---");
      Serial.println("Place a card on the reader to enroll it.");
      Serial.println("Press 'x' to exit enrollment mode.");
      currentMode = MODE_MASTER;
      playSound(800, 100);
      blinkLED(GREEN_LED_PIN, 1);
      break;
      
    case 'x':  // Exit enrollment mode
    case 'X':
      Serial.println("\n--- NORMAL MODE ---");
      Serial.println("Enrollment mode exited.");
      currentMode = MODE_STANDALONE;
      playSound(600, 100);
      blinkLED(GREEN_LED_PIN, 1);
      break;
      
    case 'l':  // List enrolled cards
    case 'L':
      Serial.println("\n--- ENROLLED CARDS ---");
      Serial.print("Total cards: ");
      Serial.print(enrolledCount);
      Serial.print(" / ");
      Serial.println(MAX_CARDS);
      
      if (enrolledCount > 0) {
        int address = 1;
        for (int i = 0; i < enrolledCount; i++) {
          uint8_t length = EEPROM.read(address);
          address++;
          
          Serial.print("Card ");
          Serial.print(i + 1);
          Serial.print(": ");
          
          for (uint8_t j = 0; j < length; j++) {
            if (EEPROM.read(address + j) < 0x10) Serial.print("0");
            Serial.print(EEPROM.read(address + j), HEX);
            if (j < length - 1) Serial.print(":");
          }
          Serial.println("");
          address += length;
        }
      } else {
        Serial.println("No cards enrolled yet.");
      }
      break;
      
    case 'd':  // Delete all cards
    case 'D':
      Serial.println("\n[WARNING] Deleting all enrolled cards...");
      deleteAllCards();
      playSound(400, 300);
      break;
      
    case 'u':  // Manual unlock
    case 'U':
      unlockDoor();
      break;
      
    case 'k':  // Manual lock
    case 'K':
      lockDoor();
      break;
      
    case 's':  // Show system status
    case 'S':
      Serial.println("\n--- SYSTEM STATUS ---");
      Serial.print("Mode:        ");
      Serial.println(currentMode == MODE_MASTER ? "Enrollment" : "Standalone");
      Serial.print("Door:        ");
      Serial.println(doorLocked ? "Locked" : "Unlocked");
      Serial.print("Enrolled:    ");
      Serial.print(enrolledCount);
      Serial.print(" / ");
      Serial.println(MAX_CARDS);
      Serial.print("Last Card:   ");
      Serial.println(lastCardUID.length() > 0 ? lastCardUID : "None");
      Serial.print("Uptime:      ");
      Serial.print(millis() / 1000);
      Serial.println(" seconds");
      break;
      
    default:
      Serial.printf("[INFO] Unknown command: %c\n", command);
      break;
  }
}

// ============================================================================
// Utility Functions
// ============================================================================

void printCardUID(uint8_t* uid, uint8_t length) {
  for (uint8_t i = 0; i < length; i++) {
    if (uid[i] < 0x10) Serial.print("0");
    Serial.print(uid[i], HEX);
    if (i < length - 1) Serial.print(":");
  }
  Serial.println("");
}

void printToSerial(const char* message) {
  Serial.println(message);
}

bool compareUID(uint8_t* uid1, uint8_t len1, uint8_t* uid2, uint8_t len2) {
  if (len1 != len2) return false;
  for (uint8_t i = 0; i < len1; i++) {
    if (uid1[i] != uid2[i]) return false;
  }
  return true;
}

// ============================================================================
// END OF PROGRAM
// ============================================================================

