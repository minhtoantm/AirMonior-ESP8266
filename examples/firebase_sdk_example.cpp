/*
 * Firebase SDK Example for ESP8266
 * 
 * This example shows how to use the Firebase Arduino Client Library
 * instead of raw HTTP requests for better reliability and features.
 */

#include <ESP8266WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"  // Provide the token generation process info
#include "addons/RTDBHelper.h"   // Provide the RTDB payload printing info and other helper functions

// Firebase configuration
#define FIREBASE_HOST "air-monitor-95e56-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_AUTH "q2r8LeIMzzmdbKzoLQMxoypysedEFDXwsa9c4mlB"  // Database secret

// WiFi credentials
#define WIFI_SSID "your-wifi-ssid"
#define WIFI_PASSWORD "your-wifi-password"

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Device info
#define DEVICE_ID "pms7003-monitor"

void setup() {
  Serial.begin(115200);
  
  // Connect to WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());

  // Configure Firebase
  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;  // Use database secret

  // Initialize Firebase
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // Set the size of WiFi rx/tx buffers in case where we want to work with large data
  fbdo.setResponseSize(4096);

  // Set the size of HTTP response buffers in case where we want to work with large data
  fbdo.setResponseSize(1024);

  Serial.println("Firebase initialized successfully!");
}

void loop() {
  // Example sensor data (replace with your actual sensor readings)
  float pm1_0 = 15.0;
  float pm2_5 = 25.0;
  float pm10 = 32.0;
  int co2_ppm = 851;
  float temperature = 28.0;
  float humidity = 88.3;
  float pressure = 1006.81;
  
  // Send data to Firebase using SDK
  if (sendDataToFirebase(pm1_0, pm2_5, pm10, co2_ppm, temperature, humidity, pressure)) {
    Serial.println("✅ Data sent to Firebase successfully!");
  } else {
    Serial.println("❌ Failed to send data to Firebase");
  }
  
  delay(30000);  // Send every 30 seconds
}

bool sendDataToFirebase(float pm1_0, float pm2_5, float pm10, int co2_ppm, 
                       float temperature, float humidity, float pressure) {
  
  // Create JSON object
  FirebaseJson json;
  
  // Add timestamp
  json.add("timestamp", (int)WiFi.getTime());
  json.add("submission_time", getFormattedTime());
  json.add("device_id", DEVICE_ID);
  
  // Add PM sensor data
  json.add("pm1_0", pm1_0);
  json.add("pm2_5", pm2_5);
  json.add("pm10", pm10);
  json.add("particles_0_3", 0);  // PMS7003 particle counts
  json.add("particles_0_5", 0);
  json.add("particles_1_0", 0);
  json.add("particles_2_5", 0);
  json.add("particles_5_0", 0);
  json.add("particles_10", 0);
  
  // Add CO2 data
  json.add("co2_ppm", co2_ppm);
  json.add("co2_valid", true);
  
  // Add BME280 data
  json.add("temperature", temperature);
  json.add("humidity", humidity);
  json.add("pressure", pressure);
  json.add("bme280_valid", true);
  
  json.add("valid", true);
  
  // Send to Firebase Realtime Database
  String path = "/air-quality/" + String(DEVICE_ID);
  
  if (Firebase.RTDB.setJSON(&fbdo, path.c_str(), &json)) {
    Serial.println("✅ Firebase write successful");
    Serial.println("Path: " + fbdo.dataPath());
    Serial.println("Type: " + fbdo.dataType());
    return true;
  } else {
    Serial.println("❌ Firebase write failed");
    Serial.println("Reason: " + fbdo.errorReason());
    return false;
  }
}

String getFormattedTime() {
  time_t now = WiFi.getTime();
  struct tm timeinfo;
  gmtime_r(&now, &timeinfo);
  
  char timeString[32];
  strftime(timeString, sizeof(timeString), "%Y-%m-%dT%H:%M:%S GMT", &timeinfo);
  return String(timeString);
}

// Alternative: Stream data (listen for real-time updates)
void setupFirebaseStream() {
  String streamPath = "/air-quality/" + String(DEVICE_ID);
  
  if (Firebase.RTDB.beginStream(&fbdo, streamPath.c_str())) {
    Serial.println("✅ Firebase stream started");
  } else {
    Serial.println("❌ Firebase stream failed: " + fbdo.errorReason());
  }
}

void handleFirebaseStream() {
  if (Firebase.RTDB.readStream(&fbdo)) {
    if (fbdo.streamDataChanged()) {
      Serial.println("📡 Stream data changed!");
      Serial.println("Path: " + fbdo.streamPath());
      Serial.println("Data: " + fbdo.stringData());
    }
  }
}

/*
 * Benefits of using Firebase SDK vs Raw HTTP:
 * 
 * ✅ Automatic authentication handling
 * ✅ Better error handling and retry logic
 * ✅ Real-time streaming capabilities
 * ✅ Automatic JSON serialization/deserialization
 * ✅ SSL/TLS security built-in
 * ✅ Connection pooling and optimization
 * ✅ Support for all Firebase features
 * ✅ Cleaner, more maintainable code
 * ✅ Better debugging and logging
 * ✅ Automatic reconnection on network issues
 */
