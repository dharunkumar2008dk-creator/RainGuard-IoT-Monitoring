#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// Hardware Pins
#define RAIN_SENSOR_PIN 34
#define TURBIDITY_SENSOR_PIN 35
#define LED_PIN 2
#define RAIN_THRESHOLD 3000

// WiFi Details
const char* ssid = "DK_DON";
const char* password = "12345678";

// Supabase Details
const char* supabaseUrl =
  "https://zbtngwekhsqkphvpmwoy.supabase.co";

const char* supabaseKey =
  "sb_publishable_NhznUDorcD3Yh75zEGmK9g_79tnx-U3";

// Upload Timing
unsigned long lastUpload = 0;
const unsigned long uploadInterval = 10000;

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // WiFi Connection
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void loop() {

  // Read Rain Sensor
  int rainValue = analogRead(RAIN_SENSOR_PIN);
  String rainStatus;

  Serial.print("Rain Sensor Value: ");
  Serial.println(rainValue);

  // Rain Detection
  if (rainValue < RAIN_THRESHOLD) {
    rainStatus = "RAIN DETECTED";
    Serial.println("🌧️ RAIN DETECTED");
    digitalWrite(LED_PIN, HIGH);
  }
  else {
    rainStatus = "NO RAIN";
    Serial.println("☀️ NO RAIN");
    digitalWrite(LED_PIN, LOW);
  }

  // Read Turbidity Sensor
  int turbidityValue =
    analogRead(TURBIDITY_SENSOR_PIN);

  Serial.print("Turbidity Sensor Value: ");
  Serial.println(turbidityValue);

  // Upload Every 10 Seconds
  if (millis() - lastUpload >= uploadInterval) {
    lastUpload = millis();

    if (WiFi.status() == WL_CONNECTED) {

      WiFiClientSecure client;
      client.setInsecure(); // Prototype testing only

      HTTPClient http;

      String serverUrl =
        String(supabaseUrl) + "/rest/v1/rain_data";

      if (http.begin(client, serverUrl)) {

        http.addHeader("Content-Type", "application/json");
        http.addHeader("apikey", supabaseKey);

        http.addHeader(
          "Authorization",
          String("Bearer ") + supabaseKey
        );

        http.addHeader("Content-Profile", "public");
        http.addHeader("Prefer", "return=minimal");

        // JSON Data
        String jsonData = "{";

        jsonData += "\"rain_value\":";
        jsonData += String(rainValue);

        jsonData += ",\"rain_status\":\"";
        jsonData += rainStatus;
        jsonData += "\"";

        jsonData += ",\"turbidity_value\":";
        jsonData += String(turbidityValue);

        jsonData += "}";

        Serial.println("Uploading to Supabase...");
        Serial.println(jsonData);

        int httpResponseCode = http.POST(jsonData);

        Serial.print("HTTP Response Code: ");
        Serial.println(httpResponseCode);

        if (httpResponseCode >= 200 &&
            httpResponseCode < 300) {
          Serial.println("Data Uploaded Successfully!");
        }
        else {
          Serial.println("Upload Failed!");
          Serial.println(http.getString());
        }

        http.end();
      }
      else {
        Serial.println("HTTP Connection Failed!");
      }
    }
    else {
      Serial.println("WiFi Disconnected!");
    }
  }

  delay(1000);
}