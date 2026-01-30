/**
 * RFID/NFC Door Lock - ESP32 Version
 * 
 * A secure and convenient IoT access solution for homes, hostels, or offices.
 * This system allows you to unlock a door using an RFID card or NFC-enabled phone.
 * Features WiFi connectivity, web admin panel, and MQTT integration.
 * 
 * Hardware:
 * - ESP32 DevKit V1
 * - PN532 NFC/RFID module (SPI interface)
 * - Relay module (5V) for solenoid lock control
 * - LEDs (green/red) for status indication
 * - Buzzer for audio feedback
 * 
 * Connections:
 * - PN532 Module (SPI):
 *   - SCK  → ESP32 GPIO 18
 *   - MISO → ESP32 GPIO 19
 *   - MOSI → ESP32 GPIO 23
 *   - SS   → ESP32 GPIO 5
 *   - VCC  → 5V, GND → GND
 * - Relay Module: Signal → GPIO 13, VCC → 5V, GND → GND
 * - Green LED: → GPIO 12
 * - Red LED: → GPIO 14
 * - Buzzer: → GPIO 27
 * 
 * Cloud Services:
 * - MQTT broker for home automation integration (Home Assistant, etc.)
 * - Optional: Firebase, Telegram notifications
 * 
 * Libraries Required:
 * - WiFi.h (built-in)
 * - WebServer.h (built-in)
 * - SPIFFS.h (built-in)
 * - PN532.h (https://github.com/elechouse/PN532)
 * - ArduinoJson (https://github.com/bblanchon/ArduinoJson)
 * - PubSubClient (https://github.com/knolleary/pubsubclient)
 */

// ============================================================================
// CONFIGURATION - EDIT THESE VALUES
// ============================================================================

// WiFi Configuration
const char* wifi_ssid = "YOUR_WIFI_SSID";          // Replace with your WiFi name
const char* wifi_password = "YOUR_WIFI_PASSWORD";  // Replace with your WiFi password

// MQTT Configuration (optional - for home automation)
#define MQTT_ENABLED true
const char* mqtt_server = "YOUR_MQTT_BROKER_IP";
const int mqtt_port = 1883;
const char* mqtt_username = "";     // Optional
const char* mqtt_password = "";     // Optional
const char* mqtt_client_id = "rfid-door-lock";
const char* mqtt_topic_door = "home/door/lock";        // Publish door status
const char* mqtt_topic_access = "home/door/access";    // Publish access events
const char* mqtt_topic_command = "home/door/command";  // Subscribe for commands

// Telegram Configuration (optional)
#define TELEGRAM_ENABLED false
const char* telegram_token = "YOUR_TELEGRAM_BOT_TOKEN";
const char* telegram_chat_id = "YOUR_TELEGRAM_CHAT_ID";

// Pin Configuration
#define PN532_SS_PIN 5        // GPIO5 - SPI Chip Select for PN532
#define PN532_MISO_PIN 19     // GPIO19 - SPI MISO
#define PN532_MOSI_PIN 23     // GPIO23 - SPI MOSI
#define PN532_SCK_PIN 18      // GPIO18 - SPI SCK
#define RELAY_PIN 13          // GPIO13 - Relay control pin
#define GREEN_LED_PIN 12      // GPIO12 - Green LED pin
#define RED_LED_PIN 14        // GPIO14 - Red LED pin
#define BUZZER_PIN 27         // GPIO27 - Buzzer pin

// System Configuration
#define UNLOCK_DURATION 5000  // milliseconds to keep door unlocked
#define UPDATE_INTERVAL 1000  // OLED/web refresh interval
#define MAX_CARDS 50          // Maximum enrolled cards
#define ADMIN_PASSWORD "admin123"  // Change this for security!

// ============================================================================
// INCLUDES
// ============================================================================

#include <WiFi.h>              // ESP32 WiFi library
#include <WebServer.h>         // ESP32 Web Server
#include <SPIFFS.h>            // SPI Flash File System
#include <FS.h>                // File System support
#include <ArduinoJson.h>       // JSON parsing/generation
#include <PubSubClient.h>      // MQTT client

// PN532 NFC libraries
#include <PN532_SPI.h>
#include <PN532.h>

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================

// Create SPI interface for PN532
SPIClass hspi(HSPI);
// PN532_SPI pn532spi(SPI, PN532_SS_PIN);
PN532_SPI pn532spi(hspi, PN532_SS_PIN);

// Create PN532 object
PN532 nfc(pn532spi);

// Create Web Server on port 80
WebServer server(80);

// Create MQTT client
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

// WiFi connection status
bool wifiConnected = false;
IPAddress localIP;

// System state
bool systemArmed = true;
bool doorLocked = true;
String lastCardUID = "";
String lastAccessUser = "";
unsigned long lastActivity = 0;
unsigned long doorOpenTime = 0;

// Card database
int enrolledCount = 0;
String cardDatabase[MAX_CARDS];
#define DB_FILE "/cards.txt"

// Timing variables
unsigned long lastUpdate = 0;
unsigned long lastMQTT = 0;

// Admin credentials
String adminPassword = ADMIN_PASSWORD;

// Operation mode
String operationMode = "access";  // "access" or "monitor"

// ============================================================================
// FUNCTION PROTOTYPES
// ============================================================================

void connectWiFi();
void initializePN532();
void initializeSPIFFS();
void initializeMQTT();
void initializeHardware();
void readCard();
void loadCardDatabase();
void saveCardDatabase();
void addCard(String uid);
bool isCardEnrolled(String uid);
void deleteCard(String uid);
void deleteAllCards();
void unlockDoor();
void lockDoor();
void processAccess(String uid);
void playSound(int freq, int duration);
void blinkLED(int pin, int times);
void handleRoot();
void handleAPI();
void handleAddCard();
void handleDeleteCard();
void handleStatus();
void handleSettings();
void handleNotFound();
void publishMQTT(const char* topic, const char* payload);
void mqttCallback(char* topic, byte* payload, unsigned int length);
void sendTelegramNotification(String message);
String generateHTML();
String generateAPIResponse();
void printCardUID(uint8_t* uid, uint8_t length);

// ============================================================================
// SETUP FUNCTION - Runs once at startup
// ============================================================================

void setup() {
  // Initialize Serial Monitor for debugging
  Serial.begin(115200);
  Serial.println("\n===========================================");
  Serial.println("  RFID/NFC Door Lock - ESP32");
  Serial.println("===========================================\n");

  // Initialize hardware
  initializeHardware();
  
  // Initialize SPIFFS for database storage
  initializeSPIFFS();
  
  // Initialize PN532 NFC module
  initializePN532();
  
  // Load card database
  loadCardDatabase();
  
  // Connect to WiFi
  connectWiFi();
  
  // Initialize MQTT if WiFi connected
  if (wifiConnected && MQTT_ENABLED) {
    initializeMQTT();
  }
  
  // Configure web server routes
  server.on("/", handleRoot);
  server.on("/api", handleAPI);
  server.on("/add", handleAddCard);
  server.on("/delete", handleDeleteCard);
  server.on("/status", handleStatus);
  server.on("/settings", handleSettings);
  server.onNotFound(handleNotFound);
  
  // Start web server
  server.begin();
  Serial.println("[OK] Web Server started");
  
  if (wifiConnected) {
    Serial.print("     Admin panel: http://");
    Serial.println(localIP);
  } else {
    Serial.println("     Check serial for local IP after WiFi connects");
  }
  
  Serial.println("\n===========================================");
  Serial.println("  System Ready - Place card to scan");
  Serial.println("===========================================\n");
}

// ============================================================================
// MAIN LOOP - Runs continuously
// ============================================================================

void loop() {
  // Handle web server requests
  server.handleClient();
  
  // Handle MQTT messages
  if (wifiConnected && MQTT_ENABLED && mqttClient.connected()) {
    mqttClient.loop();
  }
  
  // Get current time
  unsigned long currentMillis = millis();
  
  // Auto-lock door after timeout
  if (!doorLocked && (currentMillis - doorOpenTime >= UNLOCK_DURATION)) {
    lockDoor();
  }
  
  // Update display/LEDs periodically
  if (currentMillis - lastUpdate >= UPDATE_INTERVAL) {
    // Update LED status
    digitalWrite(GREEN_LED_PIN, doorLocked ? LOW : HIGH);
    lastUpdate = currentMillis;
  }
  
  // Reconnect MQTT if needed
  if (wifiConnected && MQTT_ENABLED && !mqttClient.connected()) {
    if (currentMillis - lastMQTT > 5000) {
      initializeMQTT();
      lastMQTT = currentMillis;
    }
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
  
  // Configure pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Set initial states
  digitalWrite(RELAY_PIN, LOW);    // Relay LOW = locked
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  
  // Initialize SPI for PN532
  hspi.begin(PN532_SCK_PIN, PN532_MISO_PIN, PN532_MOSI_PIN, PN532_SS_PIN);
  Serial.println("     HSPI initialized for PN532");
  
  Serial.println("[OK] All hardware initialized");
  Serial.print("     Relay: GPIO");
  Serial.println(RELAY_PIN);
  Serial.print("     Green LED: GPIO");
  Serial.println(GREEN_LED_PIN);
  Serial.print("     Red LED: GPIO");
  Serial.println(RED_LED_PIN);
  Serial.print("     Buzzer: GPIO");
  Serial.println(BUZZER_PIN);
  Serial.print("     PN532 SS: GPIO");
  Serial.println(PN532_SS_PIN);
}

// ============================================================================
// PN532 NFC Module Initialization
// ============================================================================

void initializePN532() {
  Serial.println("\n[INFO] Initializing PN532 NFC module...");
  
  // Initialize the PN532 object
  nfc.begin();
  
  // Check if PN532 is connected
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
    
    Serial.print("     Supports: ");
    if (versiondata & 0x01) Serial.print("MIFARE Ultralight ");
    if (versiondata & 0x02) Serial.print("MIFARE Classic ");
    if (versiondata & 0x04) Serial.print("MIFARE DESFire ");
    Serial.println("");
    
    // Configure the module
    nfc.SAMConfig();
    Serial.println("[OK] PN532 configured for card reading");
  } else {
    Serial.println("[ERROR] PN532 module not found!");
    Serial.println("     Check wiring connections");
    Serial.println("[WARNING] System running in limited mode");
  }
}

// ============================================================================
// SPIFFS Initialization
// ============================================================================

void initializeSPIFFS() {
  Serial.println("[INFO] Initializing SPIFFS...");
  
  if (!SPIFFS.begin(true)) {
    Serial.println("[ERROR] SPIFFS mount failed!");
    return;
  }
  
  Serial.println("[OK] SPIFFS mounted successfully");
  
  // List files
  File root = SPIFFS.open("/");
  if (root) {
    Serial.println("     Files in SPIFFS:");
    File file = root.openNextFile();
    while (file) {
      Serial.print("     - ");
      Serial.print(file.name());
      Serial.print(" (");
      Serial.print(file.size());
      Serial.println(" bytes)");
      file = root.openNextFile();
    }
  }
}

// ============================================================================
// WiFi Connection
// ============================================================================

void connectWiFi() {
  Serial.println("[INFO] Connecting to WiFi...");
  
  // WiFi in station mode
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifi_ssid, wifi_password);
  
  // Wait for connection
  int attempts = 0;
  const int maxAttempts = 30;
  
  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(500);
    attempts++;
    Serial.print(".");
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    localIP = WiFi.localIP();
    Serial.println("\n[OK] WiFi Connected!");
    Serial.print("     SSID: ");
    Serial.println(wifi_ssid);
    Serial.print("     IP Address: ");
    Serial.println(localIP);
    Serial.print("     Signal Strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\n[ERROR] WiFi connection failed!");
    Serial.println("     System will continue in offline mode");
  }
}

// ============================================================================
// MQTT Initialization
// ============================================================================

void initializeMQTT() {
  if (!MQTT_ENABLED) return;
  
  Serial.println("[INFO] Initializing MQTT...");
  
  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setCallback(mqttCallback);
  
  if (strlen(mqtt_username) > 0) {
    mqttClient.connect(mqtt_client_id, mqtt_username, mqtt_password);
  } else {
    mqttClient.connect(mqtt_client_id);
  }
  
  if (mqttClient.connected()) {
    Serial.println("[OK] MQTT connected!");
    Serial.print("     Broker: ");
    Serial.println(mqtt_server);
    
    // Subscribe to command topic
    mqttClient.subscribe(mqtt_topic_command);
    Serial.print("     Subscribed to: ");
    Serial.println(mqtt_topic_command);
  } else {
    Serial.println("[ERROR] MQTT connection failed!");
    Serial.print("     Reason: ");
    Serial.println(mqttClient.state());
  }
}

// ============================================================================
// MQTT Callback
// ============================================================================

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("[MQTT] Message arrived [");
  Serial.print(topic);
  Serial.print("]: ");
  
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);
  
  // Parse command
  if (String(topic) == mqtt_topic_command) {
    if (message == "unlock") {
      unlockDoor();
    } else if (message == "lock") {
      lockDoor();
    }
  }
}

// ============================================================================
// Card Database Management
// ============================================================================

void loadCardDatabase() {
  Serial.println("[INFO] Loading card database...");
  
  if (!SPIFFS.exists(DB_FILE)) {
    Serial.println("     No database file found");
    return;
  }
  
  File file = SPIFFS.open(DB_FILE, "r");
  if (!file) {
    Serial.println("[ERROR] Failed to open database file");
    return;
  }
  
  // Clear current database
  for (int i = 0; i < MAX_CARDS; i++) {
    cardDatabase[i] = "";
  }
  enrolledCount = 0;
  
  // Read cards from file
  while (file.available() && enrolledCount < MAX_CARDS) {
    String line = file.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      cardDatabase[enrolledCount] = line;
      enrolledCount++;
    }
  }
  
  file.close();
  
  Serial.printf("     Loaded %d cards\n", enrolledCount);
}

void saveCardDatabase() {
  Serial.println("[INFO] Saving card database...");
  
  File file = SPIFFS.open(DB_FILE, "w");
  if (!file) {
    Serial.println("[ERROR] Failed to open database for writing");
    return;
  }
  
  for (int i = 0; i < enrolledCount; i++) {
    file.println(cardDatabase[i]);
  }
  
  file.close();
  Serial.printf("     Saved %d cards\n", enrolledCount);
}

void addCard(String uid) {
  if (isCardEnrolled(uid)) {
    Serial.println("[INFO] Card already enrolled");
    return;
  }
  
  if (enrolledCount >= MAX_CARDS) {
    Serial.println("[ERROR] Database full!");
    return;
  }
  
  cardDatabase[enrolledCount] = uid;
  enrolledCount++;
  saveCardDatabase();
  
  Serial.printf("[OK] Card added: %s\n", uid.c_str());
}

bool isCardEnrolled(String uid) {
  for (int i = 0; i < enrolledCount; i++) {
    if (cardDatabase[i] == uid) {
      return true;
    }
  }
  return false;
}

void deleteCard(String uid) {
  for (int i = 0; i < enrolledCount; i++) {
    if (cardDatabase[i] == uid) {
      // Shift remaining cards
      for (int j = i; j < enrolledCount - 1; j++) {
        cardDatabase[j] = cardDatabase[j + 1];
      }
      cardDatabase[enrolledCount - 1] = "";
      enrolledCount--;
      saveCardDatabase();
      
      Serial.printf("[OK] Card deleted: %s\n", uid.c_str());
      return;
    }
  }
  Serial.println("[INFO] Card not found");
}

void deleteAllCards() {
  for (int i = 0; i < MAX_CARDS; i++) {
    cardDatabase[i] = "";
  }
  enrolledCount = 0;
  saveCardDatabase();
  
  Serial.println("[OK] All cards deleted");
}

// ============================================================================
// Card Reading
// ============================================================================

void readCard() {
  uint8_t success;
  uint8_t uid[7];
  uint8_t uidLength;
  
  // Wait for a card
  success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength);
  
  if (success) {
    // Convert UID to string
    String cardUID = "";
    for (uint8_t i = 0; i < uidLength; i++) {
      if (uid[i] < 0x10) cardUID += "0";
      cardUID += String(uid[i], HEX);
      if (i < uidLength - 1) cardUID += ":";
    }
    cardUID.toUpperCase();
    
    Serial.println("\n===========================================");
    Serial.println("[CARD DETECTED]");
    Serial.print("     UID: ");
    Serial.println(cardUID);
    Serial.print("     Length: ");
    Serial.print(uidLength);
    Serial.println(" bytes");
    Serial.println("===========================================");
    
    // Play detection sound
    playSound(600, 50);
    
    // Check if card is enrolled
    if (isCardEnrolled(cardUID)) {
      processAccess(cardUID);
      
      if (operationMode == "access") {
        unlockDoor();
      }
    } else {
      Serial.println("[DENIED] Unknown card");
      playSound(400, 300);
      blinkLED(RED_LED_PIN, 3);
    }
    
    // Prevent multiple triggers
    delay(2000);
  }
}

// ============================================================================
// Access Processing
// ============================================================================

void processAccess(String uid) {
  lastCardUID = uid;
  lastActivity = millis();
  lastAccessUser = uid;
  
  Serial.println("\n===========================================");
  Serial.println("         ACCESS GRANTED");
  Serial.println("===========================================");
  Serial.print("Card UID:  ");
  Serial.println(uid);
  
  // Print timestamp
  unsigned long seconds = millis() / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  Serial.printf("Time:      %02lu:%02lu:%02lu\n", hours % 24, minutes % 60, seconds % 60);
  Serial.println("===========================================");
  
  // Publish to MQTT
  if (MQTT_ENABLED && mqttClient.connected()) {
    StaticJsonDocument<200> doc;
    doc["uid"] = uid;
    doc["action"] = "access_granted";
    doc["timestamp"] = millis();
    
    String payload;
    serializeJson(doc, payload);
    publishMQTT(mqtt_topic_access, payload.c_str());
  }
  
  // Send Telegram notification
  sendTelegramNotification("🔓 Door unlocked by card " + uid);
  
  // Play success sound
  playSound(800, 100);
  blinkLED(GREEN_LED_PIN, 1);
}

// ============================================================================
// Door Control
// ============================================================================

void unlockDoor() {
  if (!doorLocked) return;
  
  Serial.println("[INFO] Unlocking door...");
  
  digitalWrite(RELAY_PIN, HIGH);
  doorLocked = false;
  doorOpenTime = millis();
  
  // Visual feedback
  playSound(700, 100);
  blinkLED(GREEN_LED_PIN, 1);
  
  // Publish MQTT status
  if (MQTT_ENABLED && mqttClient.connected()) {
    publishMQTT(mqtt_topic_door, "unlocked");
  }
  
  sendTelegramNotification("🚪 Door unlocked");
  
  Serial.println("[OK] Door unlocked");
}

void lockDoor() {
  if (doorLocked) return;
  
  Serial.println("[INFO] Locking door...");
  
  digitalWrite(RELAY_PIN, LOW);
  doorLocked = true;
  
  // Visual feedback
  blinkLED(GREEN_LED_PIN, 1);
  
  // Publish MQTT status
  if (MQTT_ENABLED && mqttClient.connected()) {
    publishMQTT(mqtt_topic_door, "locked");
  }
  
  sendTelegramNotification("🔒 Door locked");
  
  Serial.println("[OK] Door locked");
}

// ============================================================================
// MQTT Publish
// ============================================================================

void publishMQTT(const char* topic, const char* payload) {
  if (!MQTT_ENABLED || !mqttClient.connected()) return;
  
  if (mqttClient.publish(topic, payload)) {
    Serial.printf("[MQTT] Published to %s: %s\n", topic, payload);
  } else {
    Serial.println("[MQTT] Publish failed");
  }
}

// ============================================================================
// Telegram Notification
// ============================================================================

void sendTelegramNotification(String message) {
  if (!TELEGRAM_ENABLED) return;
  if (strlen(telegram_token) == 0 || strlen(telegram_chat_id) == 0) return;
  
  WiFiClient client;
  
  String url = String("/bot") + telegram_token + "/sendMessage";
  
  if (client.connect("api.telegram.org", 80)) {
    String body = "chat_id=" + String(telegram_chat_id) + 
                  "&text=" + message;
    
    client.print(String("POST ") + url + " HTTP/1.1\r\n");
    client.print("Host: api.telegram.org\r\n");
    client.print("Content-Type: application/x-www-form-urlencoded\r\n");
    client.print("Content-Length: " + String(body.length()) + "\r\n");
    client.print("\r\n");
    client.print(body);
    
    Serial.println("[Telegram] Notification sent");
  } else {
    Serial.println("[Telegram] Failed to send notification");
  }
}

// ============================================================================
// Sound and LED Functions
// ============================================================================

void playSound(int freq, int duration) {
  ledcAttachPin(BUZZER_PIN, 0);
  ledcSetup(0, 2000, 8);
  ledcWrite(0, 128);
  delay(duration);
  ledcWrite(0, 0);
}

void blinkLED(int pin, int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(pin, LOW);
    delay(150);
    digitalWrite(pin, HIGH);
    delay(100);
  }
}

// ============================================================================
// Web Server Handlers
// ============================================================================

void handleRoot() {
  String html = generateHTML();
  server.send(200, "text/html", html);
}

void handleAPI() {
  String json = generateAPIResponse();
  server.send(200, "application/json", json);
}

void handleAddCard() {
  if (!server.hasArg("uid") || !server.hasArg("password")) {
    server.send(400, "text/plain", "ERROR: Missing parameters");
    return;
  }
  
  String password = server.arg("password");
  String uid = server.arg("uid");
  uid.toUpperCase();
  
  if (password != adminPassword) {
    server.send(401, "text/plain", "ERROR: Invalid password");
    return;
  }
  
  addCard(uid);
  server.send(200, "text/plain", "OK: Card added");
}

void handleDeleteCard() {
  if (!server.hasArg("password")) {
    server.send(400, "text/plain", "ERROR: Missing password");
    return;
  }
  
  String password = server.arg("password");
  
  if (password != adminPassword) {
    server.send(401, "text/plain", "ERROR: Invalid password");
    return;
  }
  
  if (server.hasArg("uid")) {
    String uid = server.arg("uid");
    uid.toUpperCase();
    deleteCard(uid);
    server.send(200, "text/plain", "OK: Card deleted");
  } else {
    deleteAllCards();
    server.send(200, "text/plain", "OK: All cards deleted");
  }
}

void handleStatus() {
  if (!server.hasArg("password")) {
    server.send(400, "text/plain", "ERROR: Missing password");
    return;
  }
  
  if (server.arg("password") != adminPassword) {
    server.send(401, "text/plain", "ERROR: Invalid password");
    return;
  }
  
  String status = "{\n";
  status += "  \"enrolled\": " + String(enrolledCount) + ",\n";
  status += "  \"capacity\": " + String(MAX_CARDS) + ",\n";
  status += "  \"doorLocked\": " + String(doorLocked ? "true" : "false") + ",\n";
  status += "  \"wifi\": " + String(wifiConnected ? "true" : "false") + ",\n";
  status += "  \"lastCard\": \"" + lastCardUID + "\",\n";
  status += "  \"mode\": \"" + operationMode + "\"\n";
  status += "}";
  
  server.send(200, "application/json", status);
}

void handleSettings() {
  if (!server.hasArg("password") || !server.hasArg("mode")) {
    server.send(400, "text/plain", "ERROR: Missing parameters");
    return;
  }
  
  if (server.arg("password") != adminPassword) {
    server.send(401, "text/plain", "ERROR: Invalid password");
    return;
  }
  
  operationMode = server.arg("mode");
  server.send(200, "text/plain", "OK: Settings updated");
}

void handleNotFound() {
  server.send(404, "text/plain", "Not Found");
}

// ============================================================================
// HTML Generation
// ============================================================================

String generateHTML() {
  String html = R"(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>RFID Door Lock Admin</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body {
      font-family: 'Segoe UI', Tahoma, sans-serif;
      background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%);
      min-height: 100vh;
      color: #eee;
    }
    .container {
      max-width: 900px;
      margin: 0 auto;
      padding: 20px;
    }
    header {
      background: rgba(255,255,255,0.1);
      padding: 20px;
      border-radius: 10px;
      margin-bottom: 20px;
      text-align: center;
    }
    h1 { margin-bottom: 10px; }
    .status {
      display: flex;
      justify-content: center;
      gap: 30px;
      margin-top: 15px;
      flex-wrap: wrap;
    }
    .status-item {
      background: rgba(0,255,0,0.2);
      padding: 10px 20px;
      border-radius: 5px;
    }
    .status-item.offline { background: rgba(255,0,0,0.2); }
    .status-item.locked { background: rgba(255,165,0,0.3); }
    .card {
      background: rgba(255,255,255,0.05);
      border-radius: 10px;
      padding: 20px;
      margin-bottom: 20px;
    }
    h2 { margin-bottom: 15px; border-bottom: 1px solid rgba(255,255,255,0.2); padding-bottom: 10px; }
    .form-group { margin-bottom: 15px; }
    label { display: block; margin-bottom: 5px; }
    input, select {
      width: 100%;
      padding: 10px;
      border: 1px solid rgba(255,255,255,0.2);
      border-radius: 5px;
      background: rgba(0,0,0,0.3);
      color: #fff;
    }
    button {
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      color: white;
      border: none;
      padding: 12px 24px;
      border-radius: 5px;
      cursor: pointer;
      font-size: 16px;
      margin-right: 10px;
      margin-top: 10px;
    }
    button:hover { opacity: 0.9; }
    button.danger { background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%); }
    button.success { background: linear-gradient(135deg, #27ae60 0%, #2ecc71 100%); }
    .cards-list {
      background: #111;
      padding: 15px;
      border-radius: 5px;
      max-height: 200px;
      overflow-y: auto;
    }
    .card-item {
      padding: 8px;
      border-bottom: 1px solid #333;
      font-family: monospace;
    }
    .card-item:last-child { border-bottom: none; }
    .badge {
      display: inline-block;
      padding: 2px 8px;
      border-radius: 3px;
      font-size: 12px;
      margin-left: 10px;
    }
    .badge-success { background: #27ae60; }
    .badge-warning { background: #f39c12; }
    @media (max-width: 600px) {
      .status { flex-direction: column; gap: 10px; }
    }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <h1>🔐 RFID/NFC Door Lock Admin</h1>
      <div class="status">
        <div class="status-item)";

  html += wifiConnected ? "" : " class=\"offline\"";
  html += R(">WiFi: )";
  html += wifiConnected ? "Connected" : "Offline";
  html += R("</div>
        <div class="status-item";
  html += doorLocked ? " locked\"" : "\"";
  html += R(">Door: )";
  html += doorLocked ? "LOCKED" : "OPEN";
  html += R("</div>
        <div class="status-item">Cards: )";
  html += String(enrolledCount);
  html += R(" / )";
  html += String(MAX_CARDS);
  html += R("</div>
        <div class="status-item">Mode: )";
  html += operationMode;
  html += R("</div>
      </div>
    </header>

    <div class="card">
      <h2>➕ Add Card</h2>
      <form action="/add" method="GET">
        <div class="form-group">
          <label>Card UID</label>
          <input type="text" name="uid" required placeholder="e.g., 04:A2:5B:C3:21">
        </div>
        <div class="form-group">
          <label>Admin Password</label>
          <input type="password" name="password" required placeholder="Enter admin password">
        </div>
        <button type="submit" class="success">Add Card</button>
      </form>
    </div>

    <div class="card">
      <h2>📋 Enrolled Cards</h2>
      <form action="/delete" method="GET">
        <div class="form-group">
          <label>Card UID (leave empty to delete all)</label>
          <input type="text" name="uid" placeholder="e.g., 04:A2:5B:C3:21">
        </div>
        <div class="form-group">
          <label>Admin Password</label>
          <input type="password" name="password" required placeholder="Enter admin password">
        </div>
        <button type="submit" class="danger">Delete Card(s)</button>
      </form>
    </div>

    <div class="card">
      <h2>⚙️ Settings</h2>
      <form action="/settings" method="GET">
        <div class="form-group">
          <label>Operation Mode</label>
          <select name="mode">
            <option value="access" )";
  html += (operationMode == "access") ? "selected" : "";
  html += R(">Access Control (unlocks door)</option>
            <option value="monitor" )";
  html += (operationMode == "monitor") ? "selected" : "";
  html += R(">Monitor Only (logs access)</option>
          </select>
        </div>
        <div class="form-group">
          <label>Admin Password</label>
          <input type="password" name="password" required placeholder="Enter admin password">
        </div>
        <button type="submit">Update Settings</button>
      </form>
    </div>

    <div class="card">
      <h2>🔄 Quick Actions</h2>
      <button onclick="unlockDoor()">🔓 Unlock Door</button>
      <button onclick="lockDoor()">🔒 Lock Door</button>
      <button onclick="location.reload()">🔃 Refresh Status</button>
    </div>
  </div>

  <script>
    function unlockDoor() {
      fetch('/settings?mode=' + operationMode + '&password=' + 
            prompt('Enter password to unlock:'))
        .then(r => location.reload());
    }
    
    function lockDoor() {
      fetch('/settings?mode=' + operationMode + '&password=' +
            prompt('Enter password to lock:'))
        .then(r => location.reload());
    }
    
    // Auto-refresh every 10 seconds
    setTimeout(function() {
      window.location.reload();
    }, 10000);
  </script>
</body>
</html>)";
  
  return html;
}

// ============================================================================
// API Response Generation
// ============================================================================

String generateAPIResponse() {
  String json = "{";
  json += "\"status\": \"ok\",";
  json += "\"wifi\": " + String(wifiConnected ? "true" : "false") + ",";
  json += "\"enrolled\":" + String(enrolledCount) + ",";
  json += "\"capacity\":" + String(MAX_CARDS) + ",";
  json += "\"doorLocked\": " + String(doorLocked ? "true" : "false") + ",";
  json += "\"mode\": \"" + operationMode + "\",";
  json += "\"lastCard\": \"" + lastCardUID + "\"";
  json += "}";
  return json;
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

// ============================================================================
// END OF PROGRAM
// ============================================================================

