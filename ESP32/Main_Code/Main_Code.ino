
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <math.h>
#include <time.h>

// ==========================================
// 1. WIFI CONFIGURATION
// ==========================================

const char* WIFI_SSID = "OnePlus Nord CE 2 Lite 5G";
const char* WIFI_PASSWORD = "AKTM@2231";

// ==========================================
// 2. FIREBASE CONFIGURATION
// ==========================================

const char* API_KEY = "AIzaSyATmCKNqXBIrLQGynyNR3LSY7zvTSR1bLk";

const char* DATABASE_URL =
    "https://ecg-project-bbe98-default-rtdb.firebaseio.com";

const char* DEVICE_EMAIL =
    "muvvalapraneeth@gmail.com";

const char* DEVICE_PASSWORD =
    "AKTM@2231";

const char* DATA_PATH = "/health/latest";

// Paste trusted root CA certificates for
// Firebase Authentication and Realtime Database.
// Multiple PEM certificates may be included.

const char* ROOT_CA = R"PEM(
-----BEGIN CERTIFICATE-----
MIIFVzCCAz+gAwIBAgINAgPlk28xsBNJiGuiFzANBgkqhkiG9w0BAQwFADBHMQsw
CQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2VzIExMQzEU
MBIGA1UEAxMLR1RTIFJvb3QgUjEwHhcNMTYwNjIyMDAwMDAwWhcNMzYwNjIyMDAw
MDAwWjBHMQswCQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZp
Y2VzIExMQzEUMBIGA1UEAxMLR1RTIFJvb3QgUjEwggIiMA0GCSqGSIb3DQEBAQUA
A4ICDwAwggIKAoICAQC2EQKLHuOhd5s73L+UPreVp0A8of2C+X0yBoJx9vaMf/vo
27xqLpeXo4xL+Sv2sfnOhB2x+cWX3u+58qPpvBKJXqeqUqv4IyfLpLGcY9vXmX7w
Cl7raKb0xlpHDU0QM+NOsROjyBhsS+z8CZDfnWQpJSMHobTSPS5g4M/SCYe7zUjw
TcLCeoiKu7rPWRnWr4+wB7CeMfGCwcDfLqZtbBkOtdh+JhpFAz2weaSUKK0Pfybl
qAj+lug8aJRT7oM6iCsVlgmy4HqMLnXWnOunVmSPlk9orj2XwoSPwLxAwAtcvfaH
szVsrBhQf4TgTM2S0yDpM7xSma8ytSmzJSq0SPly4cpk9+aCEI3oncKKiPo4Zor8
Y/kB+Xj9e1x3+naH+uzfsQ55lVe0vSbv1gHR6xYKu44LtcXFilWr06zqkUspzBmk
MiVOKvFlRNACzqrOSbTqn3yDsEB750Orp2yjj32JgfpMpf/VjsPOS+C12LOORc92
wO1AK/1TD7Cn1TsNsYqiA94xrcx36m97PtbfkSIS5r762DL8EGMUUXLeXdYWk70p
aDPvOmbsB4om3xPXV2V4J95eSRQAogB/mqghtqmxlbCluQ0WEdrHbEg8QOB+DVrN
VjzRlwW5y0vtOUucxD/SVRNuJLDWcfr0wbrM7Rv1/oFB2ACYPTrIrnqYNxgFlQID
AQABo0IwQDAOBgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4E
FgQU5K8rJnEaK0gnhS9SZizv8IkTcT4wDQYJKoZIhvcNAQEMBQADggIBAJ+qQibb
C5u+/x6Wki4+omVKapi6Ist9wTrYggoGxval3sBOh2Z5ofmmWJyq+bXmYOfg6LEe
QkEzCzc9zolwFcq1JKjPa7XSQCGYzyI0zzvFIoTgxQ6KfF2I5DUkzps+GlQebtuy
h6f88/qBVRRiClmpIgUxPoLW7ttXNLwzldMXG+gnoot7TiYaelpkttGsN/H9oPM4
7HLwEXWdyzRSjeZ2axfG34arJ45JK3VmgRAhpuo+9K4l/3wV3s6MJT/KYnAK9y8J
ZgfIPxz88NtFMN9iiMG1D53Dn0reWVlHxYciNuaCp+0KueIHoI17eko8cdLiA6Ef
MgfdG+RCzgwARWGAtQsgWSl4vflVy2PFPEz0tv/bal8xa5meLMFrUKTX5hgUvYU/
Z6tGn6D/Qqc6f1zLXbBwHSs09dR2CQzreExZBfMzQsNhFRAbd03OIozUhfJFfbdT
6u9AWpQKXCBfTkBdYiJ23//OYb2MI3jSNwLgjt7RETeJ9r/tSQdirpLsQBqvFAnZ
0E6yove+7u7Y/9waLd64NnHi/Hm3lCXRSHNboTXns5lndcEZOitHTtNCjv0xyBZm
2tIMPNuzjsmhDYAPexZ3FL//2wmUspO8IFgV6dtxQ/PeEMMA3KgqlbbC1j+Qa3bb
bP6MvPJwNQzcmRk13NfIRmPVNnGuV/u3gm3c
-----END CERTIFICATE-----

)PEM";

// ==========================================
// 3. SENSOR PIN CONFIGURATION
// ==========================================

#define ECG_PIN 34
#define LO_PLUS 32
#define LO_MINUS 33

#define DHT_PIN 4
#define DHT_TYPE DHT11

#define PLOTTER_MODE false

DHT dht(DHT_PIN, DHT_TYPE);

// ==========================================
// 4. ECG VARIABLES
// ==========================================

float temperature = NAN;
float humidity = NAN;

float baseline = 0;
float filteredECG = 0;
float envelope = 0;
float threshold = 15;
float bpm = 0;

int rawECG = 0;
int loPlus = 1;
int loMinus = 1;
int validBeats = 0;

bool connected = false;
bool aboveThreshold = false;
bool initialized = false;

unsigned long lastSample = 0;
unsigned long lastBeat = 0;
unsigned long lastPrint = 0;
unsigned long lastDHT = 0;
unsigned long connectedAt = 0;

// ==========================================
// 5. FIREBASE VARIABLES
// ==========================================

String idToken = "";

unsigned long tokenCreatedAt = 0;

const unsigned long TOKEN_REFRESH_INTERVAL =
    50UL * 60UL * 1000UL;

const unsigned long FIREBASE_INTERVAL = 1000;

volatile bool firebaseConnected = false;

// ==========================================
// 6. SHARED SENSOR DATA
// ==========================================

struct SensorData {
  int ecg;
  int loPlus;
  int loMinus;
  float bpm;
  float temperature;
  float humidity;
  bool connected;
  bool bpmValid;
};

SensorData latestData = {
  0, 1, 1, 0, NAN, NAN, false, false
};

portMUX_TYPE dataMux =
    portMUX_INITIALIZER_UNLOCKED;

// ==========================================
// 7. WIFI CONNECTION
// ==========================================

bool connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  if (!PLOTTER_MODE) {
    Serial.println("\nConnecting to WiFi...");
  }

  unsigned long started = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - started < 15000) {

    vTaskDelay(pdMS_TO_TICKS(500));

    if (!PLOTTER_MODE) {
      Serial.print(".");
    }
  }

  if (WiFi.status() == WL_CONNECTED) {

    if (!PLOTTER_MODE) {
      Serial.println("\nWiFi Connected");
      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
    }

    return true;
  }

  if (!PLOTTER_MODE) {
    Serial.println("\nWiFi Connection Failed");
  }

  return false;
}

// ==========================================
// 8. TIME SYNCHRONIZATION FOR TLS
// ==========================================

bool syncClock() {

  if (time(nullptr) > 1700000000) {
    return true;
  }

  configTime(0, 0,
             "pool.ntp.org",
             "time.google.com");

  unsigned long started = millis();

  while (time(nullptr) < 1700000000 &&
         millis() - started < 15000) {

    vTaskDelay(pdMS_TO_TICKS(500));
  }

  return time(nullptr) > 1700000000;
}

// ==========================================
// 9. FIREBASE AUTHENTICATION
// ==========================================

bool authenticateFirebase() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  WiFiClientSecure client;
  client.setCACert(ROOT_CA);

  HTTPClient http;

  String url =
      "https://identitytoolkit.googleapis.com"
      "/v1/accounts:signInWithPassword?key=";

  url += API_KEY;

  if (!http.begin(client, url)) {
    return false;
  }

  http.setTimeout(10000);

  http.addHeader(
      "Content-Type",
      "application/json"
  );

  JsonDocument request;

  request["email"] = DEVICE_EMAIL;
  request["password"] = DEVICE_PASSWORD;
  request["returnSecureToken"] = true;

  String body;
  serializeJson(request, body);

  int httpCode = http.POST(body);

  String response = http.getString();

  http.end();

  if (httpCode == 200) {

    JsonDocument result;

    DeserializationError error =
        deserializeJson(result, response);

    if (error) {
      return false;
    }

    const char* token = result["idToken"];

    if (token == nullptr) {
      return false;
    }

    idToken = token;
    tokenCreatedAt = millis();

    if (!PLOTTER_MODE) {
      Serial.println(
          "Firebase Authentication Successful"
      );
    }

    return true;
  }

  idToken = "";

  if (!PLOTTER_MODE) {

    Serial.print("Firebase Auth Error: ");
    Serial.println(httpCode);

    JsonDocument errorDoc;

    if (!deserializeJson(errorDoc, response)) {
      const char* message =
          errorDoc["error"]["message"];

      if (message != nullptr) {
        Serial.println(message);
      }
    }
  }

  return false;
}

// ==========================================
// 10. SEND DATA TO FIREBASE
// ==========================================

bool sendFirebaseData(SensorData data) {

  if (WiFi.status() != WL_CONNECTED ||
      idToken.length() == 0) {

    return false;
  }

  WiFiClientSecure client;
  client.setCACert(ROOT_CA);

  HTTPClient http;

  String url = String(DATABASE_URL);

  if (url.endsWith("/")) {
    url.remove(url.length() - 1);
  }

  url += DATA_PATH;
  url += ".json?auth=";
  url += idToken;

  if (!http.begin(client, url)) {
    return false;
  }

  http.setTimeout(10000);

  http.addHeader(
      "Content-Type",
      "application/json"
  );

  JsonDocument doc;

  // Required fields for existing Python app

  doc["ecg"] = data.ecg;

  // Zero represents unavailable BPM.
  // Existing Python code treats zero as invalid.

  doc["bpm"] =
      data.bpmValid ? data.bpm : 0.0f;

  if (isnan(data.temperature)) {
    doc["temperature"] = nullptr;
  } else {
    doc["temperature"] = data.temperature;
  }

  if (isnan(data.humidity)) {
    doc["humidity"] = nullptr;
  } else {
    doc["humidity"] = data.humidity;
  }

  doc["lo_plus"] = data.loPlus;
  doc["lo_minus"] = data.loMinus;

  // Additional diagnostic fields

  doc["connected"] = data.connected;
  doc["bpm_valid"] = data.bpmValid;

  if (!data.connected) {

    doc["status"] = "DISCONNECTED";

  } else if (!data.bpmValid) {

    doc["status"] = "WAITING_FOR_BPM";

  } else {

    doc["status"] = "CONNECTED";
  }

  // Firebase server timestamp in milliseconds

  doc["timestamp"][".sv"] = "timestamp";

  String payload;
  serializeJson(doc, payload);

  int httpCode = http.PUT(payload);

  http.end();

  if (httpCode >= 200 && httpCode < 300) {

    if (!PLOTTER_MODE) {
      Serial.println("Firebase: Data Updated");
    }

    return true;
  }

  if (!PLOTTER_MODE) {
    Serial.print("Firebase Upload Error: ");
    Serial.println(httpCode);
  }

  if (httpCode == 401) {
    idToken = "";
  }

  return false;
}

// ==========================================
// 11. SEPARATE FIREBASE NETWORK TASK
// ==========================================

void firebaseTask(void* parameter) {

  while (true) {

    if (!connectWiFi()) {

      firebaseConnected = false;

      vTaskDelay(pdMS_TO_TICKS(3000));
      continue;
    }

    if (!syncClock()) {

      firebaseConnected = false;

      if (!PLOTTER_MODE) {
        Serial.println("Clock Sync Failed");
      }

      vTaskDelay(pdMS_TO_TICKS(3000));
      continue;
    }

    if (idToken.length() == 0 ||
        millis() - tokenCreatedAt >=
        TOKEN_REFRESH_INTERVAL) {

      if (!authenticateFirebase()) {

        firebaseConnected = false;

        vTaskDelay(pdMS_TO_TICKS(5000));
        continue;
      }
    }

    SensorData snapshot;

    portENTER_CRITICAL(&dataMux);

    snapshot = latestData;

    portEXIT_CRITICAL(&dataMux);

    firebaseConnected =
        sendFirebaseData(snapshot);

    vTaskDelay(
        pdMS_TO_TICKS(FIREBASE_INTERVAL)
    );
  }
}

// ==========================================
// 12. ECG SIGNAL PROCESSING
// ==========================================

void processECG(unsigned long now) {

  loPlus = digitalRead(LO_PLUS);
  loMinus = digitalRead(LO_MINUS);

  connected =
      (loPlus == LOW && loMinus == LOW);

  rawECG = analogRead(ECG_PIN);

  if (connected) {

    if (!initialized) {

      baseline = rawECG;
      filteredECG = 0;
      envelope = 0;
      bpm = 0;
      lastBeat = 0;
      validBeats = 0;
      aboveThreshold = false;
      connectedAt = now;
      initialized = true;
    }

    // Remove DC baseline

    baseline =
        0.995f * baseline +
        0.005f * rawECG;

    float signal = rawECG - baseline;

    // Smooth high-frequency noise

    filteredECG =
        0.7f * filteredECG +
        0.3f * signal;

    float amplitude = fabsf(filteredECG);

    // Adaptive envelope and threshold

    envelope = max(
        amplitude,
        envelope * 0.997f
    );

    threshold = max(
        15.0f,
        envelope * 0.55f
    );

    // Initial stabilization

    if (now - connectedAt >= 3000) {

      if (amplitude > threshold &&
          !aboveThreshold) {

        aboveThreshold = true;

        if (lastBeat == 0) {

          lastBeat = now;

        } else if (now - lastBeat >= 300) {

          unsigned long interval =
              now - lastBeat;

          lastBeat = now;

          if (interval >= 300 &&
              interval <= 2000) {

            float instantBPM =
                60000.0f / interval;

            if (validBeats < 100) {
              validBeats++;
            }

            if (validBeats == 1) {

              bpm = instantBPM;

            } else {

              bpm =
                  0.8f * bpm +
                  0.2f * instantBPM;
            }

          } else {

            bpm = 0;
            validBeats = 0;
          }
        }
      }

      if (amplitude < threshold * 0.5f) {

        aboveThreshold = false;
      }
    }

    // Reset unavailable or stale BPM

    if (lastBeat > 0 &&
        now - lastBeat > 3000) {

      bpm = 0;
      validBeats = 0;
      lastBeat = 0;
      aboveThreshold = false;
    }

  } else {

    bpm = 0;
    validBeats = 0;
    initialized = false;
    aboveThreshold = false;
    filteredECG = 0;
    envelope = 0;
    lastBeat = 0;
  }
}

// ==========================================
// 13. UPDATE SHARED SENSOR DATA
// ==========================================

void updateSharedData() {

  SensorData data;

  data.ecg = rawECG;
  data.loPlus = loPlus;
  data.loMinus = loMinus;
  data.temperature = temperature;
  data.humidity = humidity;
  data.connected = connected;

  data.bpmValid =
      connected &&
      validBeats >= 3 &&
      bpm > 0;

  data.bpm = data.bpmValid ? bpm : 0;

  portENTER_CRITICAL(&dataMux);

  latestData = data;

  portEXIT_CRITICAL(&dataMux);
}

// ==========================================
// 14. SERIAL MONITOR OUTPUT
// ==========================================

void printSensorData() {

  Serial.println(
      "----------------------------------------"
  );

  Serial.print("ECG Raw: ");
  Serial.println(rawECG);

  Serial.print("Filtered ECG: ");
  Serial.println(filteredECG);

  Serial.print("Signal Amplitude: ");
  Serial.println(envelope);

  Serial.print("Detection Threshold: ");
  Serial.println(threshold);

  Serial.print("LO+: ");
  Serial.println(loPlus);

  Serial.print("LO-: ");
  Serial.println(loMinus);

  Serial.print("BPM: ");

  if (connected && validBeats >= 3) {

    Serial.println(bpm, 1);

  } else {

    Serial.println("Unavailable");
  }

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("Electrode Status: ");

  Serial.println(
      connected ?
      "CONNECTED" :
      "DISCONNECTED"
  );

  Serial.print("WiFi: ");

  Serial.println(
      WiFi.status() == WL_CONNECTED ?
      "CONNECTED" :
      "DISCONNECTED"
  );

  Serial.print("Firebase: ");

  Serial.println(
      firebaseConnected ?
      "CONNECTED" :
      "WAITING / ERROR"
  );

  Serial.println(
      "----------------------------------------"
  );
}

// ==========================================
// 15. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(ECG_PIN, INPUT);
  pinMode(LO_PLUS, INPUT);
  pinMode(LO_MINUS, INPUT);

  analogReadResolution(12);

  analogSetPinAttenuation(
      ECG_PIN,
      ADC_11db
  );

  dht.begin();

  delay(1000);

  if (!PLOTTER_MODE) {

    Serial.println();
    Serial.println("==========================");
    Serial.println("SMART ECG HEALTH MONITOR");
    Serial.println("ESP32 + AD8232 + DHT11");
    Serial.println("Firebase Cloud Integration");
    Serial.println("==========================");
  }

  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);

  // Run Firebase operations on Core 0.
  // Arduino loop normally runs on Core 1.

  BaseType_t taskResult =
      xTaskCreatePinnedToCore(
          firebaseTask,
          "FirebaseTask",
          16384,
          nullptr,
          1,
          nullptr,
          0
      );

  if (taskResult != pdPASS) {

    Serial.println(
        "ERROR: Firebase task creation failed"
    );
  }
}

// ==========================================
// 16. MAIN LOOP
// ==========================================

void loop() {

  unsigned long now = millis();

  // ECG sampling approximately 250 Hz

  if (now - lastSample >= 4) {

    lastSample = now;

    processECG(now);

    updateSharedData();

    if (PLOTTER_MODE) {

      Serial.print("ECG:");
      Serial.print(filteredECG);

      Serial.print("\tThreshold:");
      Serial.print(threshold);

      Serial.print("\tNegativeThreshold:");
      Serial.println(-threshold);
    }
  }

  // DHT11 reading every 2 seconds

  if (now - lastDHT >= 2000) {

    lastDHT = now;

    temperature = dht.readTemperature();
    humidity = dht.readHumidity();

    updateSharedData();
  }

  // Serial Monitor output every second

  if (!PLOTTER_MODE &&
      now - lastPrint >= 1000) {

    lastPrint = now;

    printSensorData();
  }

  delay(1);
}
