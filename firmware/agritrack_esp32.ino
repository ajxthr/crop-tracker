/*
  AgriTrack RFID — ESP32 Firmware (WIP)
  -------------------------------------
  Hardware:
    - ESP32 DevKit
    - RC522 RFID Reader (SPI)     -> SDA/SS: 5, RST: 27, SCK: 18, MOSI: 23, MISO: 19
    - DS3231 RTC & SSD1306 OLED   -> SDA: 21, SCL: 22 (I2C)
    - DHT22 Temp/Humidity Sensor  -> DATA: 4
    - Status LEDs                 -> Green: 32, Yellow: 33, Red: 25
    - Active Piezo Buzzer         -> GPIO 26

  Required Arduino Libraries:
    - MFRC522
    - ArduinoJson (v7)
    - DHT sensor library (Adafruit)
    - RTClib (Adafruit)
    - Adafruit GFX Library
    - Adafruit SSD1306

  Setup:
    Replace the placeholder strings below with your own Wi-Fi and Supabase
    credentials before flashing. Never commit real secrets to a public repo.
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <SPI.h>
#include <Wire.h>
#include <MFRC522.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <RTClib.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- CONFIGURATION (REPLACE BEFORE FLASHING) ----------------
const char* WIFI_SSID        = "YOUR_WIFI_SSID";
const char* WIFI_PASS        = "YOUR_WIFI_PASSWORD";
const char* SUPABASE_URL     = "https://YOUR_PROJECT_ID.supabase.co";
const char* SUPABASE_API_KEY = "YOUR_SUPABASE_PUBLISHABLE_OR_ANON_KEY";
const char* DEFAULT_EVENT    = "CHECK"; // Options: "INTAKE", "CHECK", "DISPATCH"

// ---------------- PIN DEFINITIONS ----------------
#define SS_PIN      5
#define RST_PIN     27
#define DHT_PIN     4
#define DHT_TYPE    DHT22
#define LED_GREEN   32
#define LED_YELLOW  33
#define LED_RED     25
#define BUZZER_PIN  26

// ---------------- OLED SETTINGS ----------------
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDRESS  0x3C

// ---------------- OBJECTS ----------------
MFRC522 rfid(SS_PIN, RST_PIN);
DHT dht(DHT_PIN, DHT_TYPE);
RTC_DS3231 rtc;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------------- HELPER FUNCTIONS ----------------
void setLEDs(const String& alertLevel) {
  digitalWrite(LED_GREEN,  alertLevel == "FRESH"   ? HIGH : LOW);
  digitalWrite(LED_YELLOW, alertLevel == "WARNING" ? HIGH : LOW);
  digitalWrite(LED_RED,    alertLevel == "EXPIRED" ? HIGH : LOW);
}

void beep(int times, int durationMs) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(durationMs);
    digitalWrite(BUZZER_PIN, LOW);
    if (i < times - 1) delay(80);
  }
}

void showOLED(const String& line1, const String& line2 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 12);
  display.println(line1);
  display.drawLine(0, 28, SCREEN_WIDTH, 28, SSD1306_WHITE);
  display.setCursor(0, 38);
  display.println(line2);
  display.display();
}

String getTagUID() {
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (i > 0) uid += ":";
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  return uid;
}

String getTimestampISO() {
  if (!rtc.begin()) {
    return ""; // Fallback lets Supabase use NOW() if RTC is disconnected
  }
  DateTime now = rtc.now();
  char buf[25];
  snprintf(
    buf, sizeof(buf),
    "%04d-%02d-%02dT%02d:%02d:%02dZ",
    now.year(), now.month(), now.day(),
    now.hour(), now.minute(), now.second()
  );
  return String(buf);
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  showOLED("Connecting WiFi...", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    showOLED("WiFi Connected", WiFi.localIP().toString());
    delay(1000);
  } else {
    showOLED("WiFi Failed", "Check credentials");
    setLEDs("WARNING");
    beep(2, 150);
  }
}

void sendScanToSupabase(const String& uid) {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    if (WiFi.status() != WL_CONNECTED) return;
  }

  float tempC = dht.readTemperature();
  float humidityPct = dht.readHumidity();
  String timestamp = getTimestampISO();

  JsonDocument reqDoc;
  reqDoc["p_rfid_uid"]   = uid;
  reqDoc["p_event_type"] = DEFAULT_EVENT;
  if (!isnan(tempC))       reqDoc["p_temp_c"] = tempC;
  if (!isnan(humidityPct)) reqDoc["p_humidity_pct"] = humidityPct;
  if (timestamp.length())  reqDoc["p_scanned_at"] = timestamp;

  String requestBody;
  serializeJson(reqDoc, requestBody);

  String endpoint = String(SUPABASE_URL) + "/rest/v1/rpc/process_rfid_scan";

  WiFiClientSecure client;
  client.setInsecure(); // Note: For production, pin the Supabase root CA cert

  HTTPClient http;
  http.begin(client, endpoint);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", SUPABASE_API_KEY);
  http.addHeader("Authorization", String("Bearer ") + SUPABASE_API_KEY);

  showOLED("Sending scan...", uid);
  int httpCode = http.POST(requestBody);

  if (httpCode > 0 && httpCode < 300) {
    String response = http.getString();
    JsonDocument resDoc;
    DeserializationError err = deserializeJson(resDoc, response);

    if (!err && resDoc["error"].is<const char*>()) {
      setLEDs("EXPIRED");
      showOLED("TAG NOT FOUND", uid);
      beep(3, 120);
    } else if (!err) {
      String batchId    = resDoc["batch_id"] | "UNKNOWN";
      String alertLevel = resDoc["alert_level"] | "WARNING";
      String crop       = resDoc["crop"] | "";
      int daysLeft      = resDoc["days_remaining"] | 0;

      setLEDs(alertLevel);
      showOLED(batchId + " - " + alertLevel, crop + " (" + String(daysLeft) + "d)");

      if (alertLevel == "FRESH")        beep(1, 100);
      else if (alertLevel == "WARNING") beep(2, 150);
      else                              beep(3, 250);
    }
  } else {
    setLEDs("WARNING");
    showOLED("API ERROR", "HTTP " + String(httpCode));
    beep(2, 200);
  }

  http.end();
}

// ---------------- MAIN ----------------
void setup() {
  Serial.begin(115200);

  pinMode(LED_GREEN,  OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED,    OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  setLEDs("");

  Wire.begin(21, 22);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  showOLED("AgriTrack RFID", "Booting...");

  SPI.begin();
  rfid.PCD_Init();
  dht.begin();
  rtc.begin();

  connectWiFi();
  showOLED("Ready to Scan", "Tap crop tag...");
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    delay(50);
    return;
  }

  String uid = getTagUID();
  Serial.println("Scanned UID: " + uid);

  sendScanToSupabase(uid);

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  delay(2000);

  setLEDs("");
  showOLED("Ready to Scan", "Tap crop tag...");
}
