A/**********************************************************************************
 *  ESP8266 + 4-Channel Relay + Blynk + WiFiManager + EEPROM + Reset Button
 *  
 *  - No hardcoded SSID/PASS
 *  - Use WiFiManager captive portal to configure WiFi
 *  - Press Reset Button (GPIO0 by default) for 5s to reset WiFi
 *  - Saves relay states in EEPROM
 *  - FIXED: No relay flicker at startup (relays stay OFF until restored)
 **********************************************************************************/

#define BLYNK_TEMPLATE_ID ""
#define BLYNK_TEMPLATE_NAME "MY HOME"
#define BLYNK_AUTH_TOKEN "-"   // Your Blynk Token

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <WiFiManager.h>
#include <EEPROM.h>

// ====== Relay Pins (NodeMCU mapping) ======
#define RelayPin1 5   // D1
#define RelayPin2 4   // D2
#define RelayPin3 14  // D5
#define RelayPin4 12  // D6

#define resetPin 0    // FLASH button (GPIO0) for WiFi reset

// ====== Relay States ======
bool toggleState_1 = 0;
bool toggleState_2 = 0;
bool toggleState_3 = 0;
bool toggleState_4 = 0;

BlynkTimer timer;
char auth[] = BLYNK_AUTH_TOKEN;

// ====== Blynk Virtual Pins ======
#define VPIN_BUTTON_1 V1 
#define VPIN_BUTTON_2 V2
#define VPIN_BUTTON_3 V3 
#define VPIN_BUTTON_4 V4
#define VPIN_BUTTON_C V5

// ====== Save to EEPROM ======
void saveState() {
  EEPROM.write(0, toggleState_1);
  EEPROM.write(1, toggleState_2);
  EEPROM.write(2, toggleState_3);
  EEPROM.write(3, toggleState_4);
  EEPROM.commit();
}

// ====== Load from EEPROM ======
void loadState() {
  toggleState_1 = EEPROM.read(0);
  toggleState_2 = EEPROM.read(1);
  toggleState_3 = EEPROM.read(2);
  toggleState_4 = EEPROM.read(3);
}

// ====== WiFi Reset ======
void checkReset() {
  if (digitalRead(resetPin) == LOW) {
    delay(3000); // hold 3 sec
    if (digitalRead(resetPin) == LOW) {
      Serial.println("WiFi credentials reset...");
      WiFiManager wifiManager;
      wifiManager.resetSettings(); // Clear WiFi
      ESP.restart();
    }
  }
}

// ====== WiFi Manager Setup ======
void setupWiFi() {
  WiFiManager wifiManager;
  wifiManager.setTimeout(180); // 3 minutes portal
  if (!wifiManager.autoConnect("MY_SMART_HOME")) {
    Serial.println("Failed to connect, restarting...");
    ESP.restart();
  }
  Serial.println("WiFi connected!");
}

// ====== Blynk Relay Control ======
BLYNK_WRITE(VPIN_BUTTON_1) {
  toggleState_1 = param.asInt();
  digitalWrite(RelayPin1, !toggleState_1);
  saveState();
}
BLYNK_WRITE(VPIN_BUTTON_2) {
  toggleState_2 = param.asInt();
  digitalWrite(RelayPin2, !toggleState_2);
  saveState();
}
BLYNK_WRITE(VPIN_BUTTON_3) {
  toggleState_3 = param.asInt();
  digitalWrite(RelayPin3, !toggleState_3);
  saveState();
}
BLYNK_WRITE(VPIN_BUTTON_4) {
  toggleState_4 = param.asInt();
  digitalWrite(RelayPin4, !toggleState_4);
  saveState();
}
BLYNK_WRITE(VPIN_BUTTON_C) {
  toggleState_1 = toggleState_2 = toggleState_3 = toggleState_4 = 0;
  digitalWrite(RelayPin1, HIGH);
  digitalWrite(RelayPin2, HIGH);
  digitalWrite(RelayPin3, HIGH);
  digitalWrite(RelayPin4, HIGH);
  Blynk.virtualWrite(VPIN_BUTTON_1, 0);
  Blynk.virtualWrite(VPIN_BUTTON_2, 0);
  Blynk.virtualWrite(VPIN_BUTTON_3, 0);
  Blynk.virtualWrite(VPIN_BUTTON_4, 0);
  saveState();
}

// ====== Setup ======
void setup() {
  Serial.begin(9600);
  EEPROM.begin(512);

  // Relay init: set OUTPUT and keep OFF before anything else
  pinMode(RelayPin1, OUTPUT); digitalWrite(RelayPin1, HIGH);
  pinMode(RelayPin2, OUTPUT); digitalWrite(RelayPin2, HIGH);
  pinMode(RelayPin3, OUTPUT); digitalWrite(RelayPin3, HIGH);
  pinMode(RelayPin4, OUTPUT); digitalWrite(RelayPin4, HIGH);

  pinMode(resetPin, INPUT_PULLUP);

  // Load previous state
  loadState();
  digitalWrite(RelayPin1, !toggleState_1);
  digitalWrite(RelayPin2, !toggleState_2);
  digitalWrite(RelayPin3, !toggleState_3);
  digitalWrite(RelayPin4, !toggleState_4);

  // WiFi + Blynk
  setupWiFi();
  Blynk.config(auth);

  // Push states to Blynk
  Blynk.virtualWrite(VPIN_BUTTON_1, toggleState_1);
  Blynk.virtualWrite(VPIN_BUTTON_2, toggleState_2);
  Blynk.virtualWrite(VPIN_BUTTON_3, toggleState_3);
  Blynk.virtualWrite(VPIN_BUTTON_4, toggleState_4);

  Serial.println("Setup complete!");
}

// ====== Loop ======
void loop() {
  checkReset();
  Blynk.run();
  timer.run();
}
