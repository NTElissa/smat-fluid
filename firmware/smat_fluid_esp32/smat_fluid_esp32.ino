/*
 * SMAT Fluid - Smart IV Monitoring System
 * ESP32 Firmware for Remera Rukoma Hospital Research Prototype
 *
 * Features:
 * - Load cell / weight sensor for fluid level detection
 * - Local buzzer alert when offline (low level or air bubble)
 * - EEPROM storage for readings when WiFi is unavailable
 * - HTTP POST to backend when connected
 *
 * Hardware: ESP32, HX711 load cell amplifier, buzzer, optional air bubble sensor
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>

// ─── Configuration ───────────────────────────────────────────────
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL = "http://192.168.1.100:8080/api/iv-monitors/device/DEVICE-001/reading";
const char* DEVICE_API_KEY = "smat-fluid-device-key";
const char* DEVICE_ID = "DEVICE-001";

// Pin assignments
const int BUZZER_PIN = 25;
const int HX711_DOUT = 19;
const int HX711_SCK = 18;
const int AIR_BUBBLE_PIN = 34;

// Thresholds (percentage)
const float LOW_LEVEL_THRESHOLD = 20.0;
const float HIGH_LEVEL_THRESHOLD = 95.0;
const int READING_INTERVAL_MS = 30000;  // 30 seconds
const int OFFLINE_SYNC_INTERVAL_MS = 60000;

Preferences preferences;
unsigned long lastReading = 0;
unsigned long lastSync = 0;
int offlineReadingCount = 0;
float currentLevel = 100.0;
bool airBubbleDetected = false;
bool buzzerActive = false;

// ─── EEPROM / Preferences Storage ────────────────────────────────
void storeOfflineReading(float level, bool airBubble) {
  String key = "reading_" + String(offlineReadingCount);
  StaticJsonDocument<128> doc;
  doc["level"] = level;
  doc["airBubble"] = airBubble;
  doc["timestamp"] = millis();

  String json;
  serializeJson(doc, json);
  preferences.putString(key.c_str(), json);
  offlineReadingCount++;
  preferences.putInt("count", offlineReadingCount);
}

void syncOfflineReadings() {
  if (offlineReadingCount == 0) return;
  if (WiFi.status() != WL_CONNECTED) return;

  for (int i = 0; i < offlineReadingCount; i++) {
    String key = "reading_" + String(i);
    String json = preferences.getString(key.c_str(), "");
    if (json.length() == 0) continue;

    StaticJsonDocument<128> doc;
    deserializeJson(doc, json);

    HTTPClient http;
    http.begin(SERVER_URL);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Device-Key", DEVICE_API_KEY);

    StaticJsonDocument<256> payload;
    payload["level"] = doc["level"];
    payload["airBubbleDetected"] = doc["airBubble"];
    payload["offlineStored"] = true;

    String body;
    serializeJson(payload, body);
    http.POST(body);
    http.end();

    preferences.remove(key.c_str());
  }

  offlineReadingCount = 0;
  preferences.putInt("count", 0);
}

// ─── Sensor Reading ──────────────────────────────────────────────
float readFluidLevel() {
  // Simulated weight-based level calculation
  // In production: read HX711 load cell and convert weight to percentage
  // float weight = scale.get_units(5);
  // return (weight / FULL_BAG_WEIGHT) * 100.0;

  static float simulatedLevel = 100.0;
  simulatedLevel = max(0.0f, simulatedLevel - 0.5f);
  if (simulatedLevel <= 5.0f) simulatedLevel = 100.0f;  // Simulate bag change
  return simulatedLevel;
}

bool readAirBubble() {
  return digitalRead(AIR_BUBBLE_PIN) == HIGH;
}

// ─── Local Buzzer (Offline Alert) ────────────────────────────────
void updateBuzzer(float level, bool airBubble) {
  bool shouldBuzz = (level <= LOW_LEVEL_THRESHOLD) || airBubble;

  if (shouldBuzz && !buzzerActive) {
    tone(BUZZER_PIN, 1000, 500);
    buzzerActive = true;
  } else if (!shouldBuzz) {
    buzzerActive = false;
    noTone(BUZZER_PIN);
  }
}

// ─── Send Reading to Server ──────────────────────────────────────
bool sendReading(float level, bool airBubble, bool offlineStored = false) {
  if (WiFi.status() != WL_CONNECTED) {
    storeOfflineReading(level, airBubble);
    return false;
  }

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Device-Key", DEVICE_API_KEY);

  StaticJsonDocument<256> doc;
  doc["level"] = level;
  doc["flowRate"] = 125;
  doc["airBubbleDetected"] = airBubble;
  doc["offlineStored"] = offlineStored;

  String body;
  serializeJson(doc, body);

  int httpCode = http.POST(body);
  http.end();

  return httpCode == 200;
}

// ─── Setup ───────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(AIR_BUBBLE_PIN, INPUT);

  preferences.begin("smat-fluid", false);
  offlineReadingCount = preferences.getInt("count", 0);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("SMAT Fluid IV Monitor starting...");
  Serial.print("Device ID: ");
  Serial.println(DEVICE_ID);

  // Startup beep
  tone(BUZZER_PIN, 800, 200);
  delay(300);
  tone(BUZZER_PIN, 1200, 200);
}

// ─── Main Loop ───────────────────────────────────────────────────
void loop() {
  unsigned long now = millis();

  if (now - lastReading >= READING_INTERVAL_MS) {
    lastReading = now;
    currentLevel = readFluidLevel();
    airBubbleDetected = readAirBubble();

    updateBuzzer(currentLevel, airBubbleDetected);
    sendReading(currentLevel, airBubbleDetected);

    Serial.printf("Level: %.1f%% | Air: %s | WiFi: %s\n",
      currentLevel,
      airBubbleDetected ? "YES" : "NO",
      WiFi.status() == WL_CONNECTED ? "Connected" : "Offline");
  }

  if (now - lastSync >= OFFLINE_SYNC_INTERVAL_MS) {
    lastSync = now;
    syncOfflineReadings();
  }

  // Reconnect WiFi if disconnected
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
  }

  delay(100);
}
