
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <math.h>

// ==================================
// WIFI & BASE44 SETTINGS
// ==================================

const char* WIFI_SSID = "M39 Guest";
const char* WIFI_PASSWORD = "Gue$T@M39!";
const char* API_KEY = "e3dbb1751f35c807e5cbd2f7805693602ccc491474db5d5327dcaa84495902e3";

const char* API_URL =
  "https://didao-smart-agri.base44.app/api/public-routes/receive-telemetry";

const char* DEVICE_ID = "esp32-01";

// ==================================
// SENSOR PINS
// ==================================

#define SOIL_PIN 34
#define PH_PIN 35
#define TDS_PIN 32
#define DHT_PIN 4
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

// ==================================
// TIMING
// ==================================

const unsigned long INTERVAL = 10000;
unsigned long lastSend = 0;

// ==================================
// ANALOG FUNCTIONS
// ==================================

int readAverage(int pin) {
  long total = 0;

  for (int i = 0; i < 20; i++) {
    total += analogRead(pin);
    delay(10);
  }

  return total / 20;
}

float readVoltage(int pin) {
  long total = 0;

  for (int i = 0; i < 20; i++) {
    total += analogReadMilliVolts(pin);
    delay(10);
  }

  return total / 20000.0f;
}

// ==================================
// WIFI CONNECTION
// ==================================

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.println("Connecting to WiFi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 15000) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi failed.");
  }
}

// ==================================
// SEND DATA TO BASE44
// ==================================

void sendData(const String& json) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No WiFi. Data not sent.");
    return;
  }

  WiFiClientSecure client;

  // TESTING ONLY:
  // Certificate verification disabled.
  // Replace with trusted TLS before
  // permanent deployment.
  client.setInsecure();
  client.setTimeout(15000);
  HTTPClient http;
 http.setConnectTimeout(15000);
 http.setTimeout(15000);
 http.setReuse(false);
  if (!http.begin(client, API_URL)) {
    Serial.println("HTTP initialization failed.");
    return;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  http.addHeader(
    "x-device-key",
    API_KEY
  );

  http.setTimeout(10000);

  Serial.println("Sending to Base44...");

  int status = http.POST(json);

  Serial.print("HTTP status: ");
  Serial.println(status);

  if (status > 0) {
    Serial.print("Response: ");
    Serial.println(http.getString());
  } else {
    Serial.print("Connection error: ");
    Serial.println(http.errorToString(status));
  }

  if (status == 201) {
    Serial.println("Reading accepted!");
  } else {
    Serial.println("Upload not confirmed.");
  }

  http.end();
}

// ==================================
// SETUP
// ==================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("======================");
  Serial.println("DIDAO SMART AGRICULTURE");
  Serial.println("ESP32 STARTING...");
  Serial.println("======================");

  analogReadResolution(12);

  analogSetPinAttenuation(
    SOIL_PIN, ADC_11db
  );

  analogSetPinAttenuation(
    PH_PIN, ADC_11db
  );

  analogSetPinAttenuation(
    TDS_PIN, ADC_11db
  );

  dht.begin();

  WiFi.mode(WIFI_STA);
  connectWiFi();

  Serial.println("DIDAO ESP32 READY");
}

// ==================================
// MAIN LOOP
// ==================================

void loop() {
  if (millis() - lastSend < INTERVAL) {
    delay(100);
    return;
  }

  lastSend = millis();

  // ==================================
  // SOIL MOISTURE
  // ==================================

  int soilRaw = readAverage(SOIL_PIN);

  // Original ESP32 ADC range: 0-4095.
  // This is ADC %, not true moisture %.
  float soilPercent =
    constrain(
      soilRaw * 100.0f / 4095.0f,
      0.0f,
      100.0f
    );

  // ==================================
  // PH SENSOR
  // ==================================

  int phRaw = readAverage(PH_PIN);
  float phVoltage = readVoltage(PH_PIN);

  // Uncalibrated demonstration estimate.
  float phValue =
    constrain(
      7.0f + (1.65f - phVoltage) / 0.15f,
      0.0f,
      14.0f
    );

  // ==================================
  // TDS SENSOR
  // ==================================

  int tdsRaw = readAverage(TDS_PIN);
  float tdsVoltage = readVoltage(TDS_PIN);

  // Approximation for certain
  // Gravity-style analog TDS modules.
  float v = tdsVoltage;

  float tdsPPM =
    (133.42f * v * v * v
    - 255.86f * v * v
    + 857.39f * v) * 0.5f;

  tdsPPM = max(0.0f, tdsPPM);

  // ==================================
  // DHT22
  // ==================================

  float temperature =
    dht.readTemperature();

  float humidity =
    dht.readHumidity();

  bool dhtValid =
    isfinite(temperature) &&
    isfinite(humidity) &&
    temperature >= -40 &&
    temperature <= 80 &&
    humidity >= 0 &&
    humidity <= 100;

  // ==================================
  // SERIAL MONITOR OUTPUT
  // ==================================

  Serial.println();
  Serial.println("===== DIDAO LIVE DATA =====");

  Serial.print("Soil raw: ");
  Serial.println(soilRaw);

  Serial.print("Soil ADC percentage: ");
  Serial.print(soilPercent, 1);
  Serial.println(" %");

  Serial.print("pH raw: ");
  Serial.println(phRaw);

  Serial.print("pH estimated: ");
  Serial.println(phValue, 2);

  Serial.print("TDS raw: ");
  Serial.println(tdsRaw);

  Serial.print("TDS estimated: ");
  Serial.print(tdsPPM, 1);
  Serial.println(" ppm");

  if (dhtValid) {
    Serial.print("Temperature: ");
    Serial.print(temperature, 2);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity, 2);
    Serial.println(" %");
  } else {
    Serial.println("DHT22 unavailable");
  }

  // ==================================
  // BUILD JSON FOR BASE44
  // ==================================

  String json = "{";

  json += "\"device_id\":\"";
  json += DEVICE_ID;
  json += "\"";

  json += ",\"soil_raw\":";
  json += String(soilRaw);

  json += ",\"soil_moisture_percent\":";
  json += String(soilPercent, 1);

  json += ",\"ph_raw\":";
  json += String(phRaw);

  json += ",\"ph_voltage\":";
  json += String(phVoltage, 3);

  json += ",\"ph_estimated\":";
  json += String(phValue, 2);

  json += ",\"tds_raw\":";
  json += String(tdsRaw);

  json += ",\"tds_voltage\":";
  json += String(tdsVoltage, 3);

  json += ",\"tds_ppm\":";
  json += String(tdsPPM, 1);

  if (dhtValid) {
    json += ",\"temperature_c\":";
    json += String(temperature, 2);

    json += ",\"humidity_percent\":";
    json += String(humidity, 2);
  }

  json += "}";

  // ==================================
  // SEND TO BASE44
  // ==================================

  Serial.println();
  Serial.println("JSON payload:");
  Serial.println(json);

  connectWiFi();
  sendData(json);

  Serial.println("======================");
}
