#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <SoftwareSerial.h>
#include <time.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
// Firebase SDK
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include "config.h"
#include "web_content.h"
#include "web_styles.h"
#include "oled_display.h"

// Create instances
SoftwareSerial pmsSerial(PMS_RX_PIN, PMS_TX_PIN);
ESP8266WebServer server(WEB_SERVER_PORT);
Adafruit_BME280 bme; // BME280 sensor instance

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig firebaseConfig;

// Global variables
SensorData currentData = {0};  // Initialize all fields to 0
unsigned long lastUpdate = 0;
unsigned long lastCO2Update = 0;


unsigned long lastArmbianSend = 0;
unsigned long lastFirebaseSend = 0;

// NTP time variables
unsigned long lastNTPUpdate = 0;
bool timeInitialized = false;

// BME280 variables
unsigned long lastBME280Update = 0;

// OLED display variables
unsigned long lastDisplayUpdate = 0;

// Configuration storage in EEPROM
#include <EEPROM.h>
#define EEPROM_SIZE 512
#define CONFIG_VERSION 1

struct ConfigData {
  int version;
  char wifi_ssid[32];
  char wifi_password[64];
  char device_hostname[32];
  float bme280_temp_offset;
  float bme280_humidity_offset;
  float bme280_pressure_offset;
  char armbian_host[16];
  int armbian_port;
  char firebase_host[128];
  int timezone_offset;
  unsigned long firebase_interval;
  unsigned long armbian_interval;
  bool use_24hour_format;  // true = 24-hour (HH:MM), false = 12-hour (HH:MM AM/PM)
};

ConfigData config;


// Function declarations
bool readPMSData();
bool readCO2Data();
bool readBME280Data();
void initializeBME280();
void handleRoot();
void handleData();
void handleCSS();
void loadConfig();
void saveConfig();
void handleConfig();
void handleConfigSave();
void sendToArmbianHub();
void sendToFirebaseRealtime();
String formatTimestamp(unsigned long timestamp);
void initializeNTP();
void updateNTPTime();
time_t getCurrentUnixTime();
String getCurrentTimeString();

void setup() {
  Serial.begin(SERIAL_BAUD);
  pmsSerial.begin(PMS_BAUD);

  // Load configuration from EEPROM
  loadConfig();

  // Initialize CO2 sensor pin
  #if ENABLE_CO2_SENSOR
  pinMode(CO2_PWM_PIN, INPUT);
  #endif

  Serial.println("\nPMS7003 + MH-Z19C + BME280 Air Quality Monitor - PlatformIO");
  Serial.println("============================================================");
  Serial.printf("Firmware compiled: %s %s\n", __DATE__, __TIME__);
  Serial.println();

  // Initialize OLED display first
  #if ENABLE_OLED_DISPLAY
  Serial.println("🖥️  Initializing OLED display...");
  if (oledDisplay.begin()) {
    oledDisplay.showBootScreen();
    delay(2000); // Show boot screen for 2 seconds
  } else {
    Serial.println("❌ OLED display initialization failed");
  }
  #endif



  // Initialize BME280 sensor
  #if ENABLE_OLED_DISPLAY
  oledDisplay.showSensorInit("BME280", false);
  delay(1000);
  #endif

  initializeBME280();

  #if ENABLE_OLED_DISPLAY
  oledDisplay.showSensorInit("BME280", true);
  delay(1000);
  #endif

  // Initialize WiFi
  WiFi.hostname(config.device_hostname);
  WiFi.begin(config.wifi_ssid, config.wifi_password);

  Serial.print("Connecting to WiFi");

  #if ENABLE_OLED_DISPLAY
  oledDisplay.setState(DISPLAY_WIFI_CONNECTING);
  #endif

  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    wifiAttempts++;

    #if ENABLE_OLED_DISPLAY
    oledDisplay.showWiFiConnecting(config.wifi_ssid, wifiAttempts);
    #endif

    // Prevent infinite loop
    if (wifiAttempts > 60) { // 30 seconds timeout
      Serial.println("\n❌ WiFi connection timeout");
      #if ENABLE_OLED_DISPLAY
      oledDisplay.showErrorScreen("WiFi Connection Failed");
      #endif
      ESP.restart();
    }
  }
  
  Serial.println();
  Serial.print("Connected! IP address: ");
  Serial.println(WiFi.localIP());

  // Show WiFi connected on OLED
  #if ENABLE_OLED_DISPLAY
  oledDisplay.showWiFiConnected(config.wifi_ssid, WiFi.localIP().toString());
  delay(3000);
  #endif
  
  // Start mDNS
  if (MDNS.begin(config.device_hostname)) {
    Serial.print("mDNS responder started: http://");
    Serial.print(config.device_hostname);
    Serial.println(".local");
    MDNS.addService("http", "tcp", WEB_SERVER_PORT);
  } else {
    Serial.println("Error starting mDNS");
  }

  // Setup OTA updates
  ArduinoOTA.setHostname(config.device_hostname);
  ArduinoOTA.setPassword("pms7003"); // OTA password for security

  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else { // U_SPIFFS
      type = "filesystem";
    }
    Serial.println("Start updating " + type);
  });

  ArduinoOTA.onEnd([]() {
    Serial.println("\nEnd");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) {
      Serial.println("Auth Failed");
    } else if (error == OTA_BEGIN_ERROR) {
      Serial.println("Begin Failed");
    } else if (error == OTA_CONNECT_ERROR) {
      Serial.println("Connect Failed");
    } else if (error == OTA_RECEIVE_ERROR) {
      Serial.println("Receive Failed");
    } else if (error == OTA_END_ERROR) {
      Serial.println("End Failed");
    }
  });

  ArduinoOTA.begin();
  Serial.println("OTA Ready");

  // Initialize NTP time synchronization
  initializeNTP();

  // Initialize Firebase
  #if ENABLE_FIREBASE_SYNC
  Serial.println("🔥 Initializing Firebase...");
  firebaseConfig.host = FIREBASE_HOST;
  firebaseConfig.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&firebaseConfig, &auth);
  Firebase.reconnectWiFi(true);

  // Set the size of WiFi rx/tx buffers for large data
  fbdo.setResponseSize(4096);

  Serial.println("✅ Firebase initialized successfully!");
  #endif

  // Setup web server routes
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/style.css", handleCSS);
  server.on("/config", handleConfig);
  server.on("/config/save", HTTP_POST, handleConfigSave);

  server.begin();

  Serial.println("Web server started");
  Serial.println("Ready to read PMS7003 data...");

  // Debug: Print initial sensor data state
  Serial.printf("DEBUG: Initial sensor data - PM2.5: %d, PM1: %d, PM10: %d, Valid: %s\n",
                currentData.pm2_5_atm, currentData.pm1_0_atm, currentData.pm10_atm,
                currentData.valid ? "true" : "false");

  // Show ready screen on OLED
  #if ENABLE_OLED_DISPLAY
  oledDisplay.showReady();
  delay(2000);
  oledDisplay.setState(DISPLAY_DATA);
  #endif
}

void loop() {
  server.handleClient();
  MDNS.update();
  ArduinoOTA.handle();

  // Update NTP time periodically
  updateNTPTime();

  // Read PMS7003 data periodically
  if (millis() - lastUpdate > UPDATE_INTERVAL) {
    bool pmsSuccess = readPMSData();
    if (!pmsSuccess) {
      Serial.println("DEBUG: Failed to read PMS data");
    }
    lastUpdate = millis();
  }

  // Read CO2 data periodically (every 10 seconds)
  #if ENABLE_CO2_SENSOR
  if (millis() - lastCO2Update > 10000) {
    readCO2Data();
    lastCO2Update = millis();
  }
  #endif

  // Read BME280 data periodically (every 5 seconds)
  #if ENABLE_BME280_SENSOR
  if (millis() - lastBME280Update > 5000) {
    readBME280Data();
    lastBME280Update = millis();
  }
  #endif

  // Update OLED display periodically (every 3 seconds)
  #if ENABLE_OLED_DISPLAY
  if (millis() - lastDisplayUpdate > 3000) {
    if (oledDisplay.getState() == DISPLAY_DATA) {
      // Use real sensor data with configured time format
      oledDisplay.showDataScreen(&currentData, config.use_24hour_format);
    }
    lastDisplayUpdate = millis();
  }
  #endif

  // Data transmission
  if (millis() - lastUpdate > UPDATE_INTERVAL) {

    // Send data to Armbian hub every minute
    if (ENABLE_ARMBIAN_SYNC && millis() - lastArmbianSend > ARMBIAN_SEND_INTERVAL) {
      sendToArmbianHub();
      lastArmbianSend = millis();
    }

    // Send data to Firebase Realtime Database every 30 seconds
    if (ENABLE_FIREBASE_SYNC && millis() - lastFirebaseSend > FIREBASE_SEND_INTERVAL) {
      sendToFirebaseRealtime();
      lastFirebaseSend = millis();
    }
  }
}

bool readPMSData() {
  uint8_t buffer[32];
  int idx = 0;
  bool inFrame = false;

  // Clear any existing data
  while (pmsSerial.available()) {
    pmsSerial.read();
  }

  // Serial.println("DEBUG: Starting PMS7003 data read...");

  // Wait for data
  unsigned long timeout = millis() + 1000;
  while (millis() < timeout) {
    if (pmsSerial.available()) {
      uint8_t c = pmsSerial.read();

      if (!inFrame) {
        if (c == 0x42) {
          buffer[0] = c;
          idx = 1;
          inFrame = true;
          // Serial.println("DEBUG: Found PMS frame start (0x42)");
        }
      } else {
        buffer[idx++] = c;

        if (idx >= 32) {
          // Verify frame
          if (buffer[0] == 0x42 && buffer[1] == 0x4D) {
            Serial.println("DEBUG: Valid PMS frame header found");
            uint16_t checksum = 0;
            for (int i = 0; i < 30; i++) {
              checksum += buffer[i];
            }

            uint16_t frameChecksum = (buffer[30] << 8) | buffer[31];

            if (checksum == frameChecksum) {
              Serial.println("DEBUG: PMS checksum valid, parsing data...");
              // Parse data
              currentData.pm1_0_cf1 = (buffer[4] << 8) | buffer[5];
              currentData.pm2_5_cf1 = (buffer[6] << 8) | buffer[7];
              currentData.pm10_cf1 = (buffer[8] << 8) | buffer[9];
              currentData.pm1_0_atm = (buffer[10] << 8) | buffer[11];
              currentData.pm2_5_atm = (buffer[12] << 8) | buffer[13];
              currentData.pm10_atm = (buffer[14] << 8) | buffer[15];
              currentData.particles_0_3 = (buffer[16] << 8) | buffer[17];
              currentData.particles_0_5 = (buffer[18] << 8) | buffer[19];
              currentData.particles_1_0 = (buffer[20] << 8) | buffer[21];
              currentData.particles_2_5 = (buffer[22] << 8) | buffer[23];
              currentData.particles_5_0 = (buffer[24] << 8) | buffer[25];
              currentData.particles_10 = (buffer[26] << 8) | buffer[27];
              currentData.valid = true;

              Serial.printf("PMS SUCCESS - PM1.0: %d, PM2.5: %d, PM10: %d ug/m3\n",
                           currentData.pm1_0_atm, currentData.pm2_5_atm, currentData.pm10_atm);
              return true;
            } else {
              Serial.printf("DEBUG: PMS checksum mismatch - calculated: %d, frame: %d\n", checksum, frameChecksum);
            }
          } else {
            Serial.printf("DEBUG: Invalid PMS frame header - 0x%02X 0x%02X\n", buffer[0], buffer[1]);
          }
          inFrame = false;
          idx = 0;
        }
      }
    }
  }

  Serial.println("DEBUG: PMS read timeout - no valid data received");
  currentData.valid = false;
  return false;
}

void handleRoot() {
  server.send_P(200, "text/html", HTML_PAGE);
}

void handleData() {
  String json = "{";
  json += "\"pm1_0\":" + String(currentData.pm1_0_atm) + ",";
  json += "\"pm2_5\":" + String(currentData.pm2_5_atm) + ",";
  json += "\"pm10\":" + String(currentData.pm10_atm) + ",";
  json += "\"particles_0_3\":" + String(currentData.particles_0_3) + ",";
  json += "\"particles_0_5\":" + String(currentData.particles_0_5) + ",";
  json += "\"particles_1_0\":" + String(currentData.particles_1_0) + ",";
  json += "\"particles_2_5\":" + String(currentData.particles_2_5) + ",";
  json += "\"particles_5_0\":" + String(currentData.particles_5_0) + ",";
  json += "\"particles_10\":" + String(currentData.particles_10) + ",";
  json += "\"co2_ppm\":" + String(currentData.co2_ppm) + ",";
  json += "\"co2_valid\":" + String(currentData.co2_valid ? "true" : "false") + ",";
  json += "\"temperature\":" + String(currentData.temperature, 2) + ",";
  json += "\"humidity\":" + String(currentData.humidity, 2) + ",";
  json += "\"pressure\":" + String(currentData.pressure, 2) + ",";
  json += "\"bme280_valid\":" + String(currentData.bme280_valid ? "true" : "false") + ",";
  json += "\"valid\":" + String(currentData.valid ? "true" : "false");
  json += "}";

  server.send(200, "application/json", json);
}

void handleCSS() {
  server.send_P(200, "text/css", CSS_STYLES);
}





String formatTimestamp(unsigned long timestamp) {
  // Simple timestamp formatting (you could enhance this with real time)
  unsigned long hours = (timestamp / 3600) % 24;
  unsigned long minutes = (timestamp / 60) % 60;
  return String(hours) + ":" + (minutes < 10 ? "0" : "") + String(minutes);
}

void sendToArmbianHub() {
  if (!currentData.valid) {
    Serial.println("No valid data to send to Armbian hub");
    return;
  }

  WiFiClient client;
  HTTPClient http;

  String url = "http://" + String(ARMBIAN_HUB_HOST) + ":" + String(ARMBIAN_HUB_PORT) + "/data";

  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  // Create JSON payload with timestamp (same as Firebase)
  time_t unixTimestamp = getCurrentUnixTime();
  String timeString = getCurrentTimeString();
  String payload = "{";
  payload += "\"timestamp\":" + String(unixTimestamp) + ",";
  payload += "\"submission_time\":\"" + timeString + "\",";
  payload += "\"device_id\":\"" + String(DEVICE_HOSTNAME) + "\",";
  payload += "\"pm1_0\":" + String(currentData.pm1_0_atm) + ",";
  payload += "\"pm2_5\":" + String(currentData.pm2_5_atm) + ",";
  payload += "\"pm10\":" + String(currentData.pm10_atm) + ",";
  payload += "\"particles_0_3\":" + String(currentData.particles_0_3) + ",";
  payload += "\"particles_0_5\":" + String(currentData.particles_0_5) + ",";
  payload += "\"particles_1_0\":" + String(currentData.particles_1_0) + ",";
  payload += "\"particles_2_5\":" + String(currentData.particles_2_5) + ",";
  payload += "\"particles_5_0\":" + String(currentData.particles_5_0) + ",";
  payload += "\"particles_10\":" + String(currentData.particles_10) + ",";
  payload += "\"co2_ppm\":" + String(currentData.co2_ppm) + ",";
  payload += "\"co2_valid\":" + String(currentData.co2_valid ? "true" : "false") + ",";
  payload += "\"temperature\":" + String(currentData.temperature, 2) + ",";
  payload += "\"humidity\":" + String(currentData.humidity, 2) + ",";
  payload += "\"pressure\":" + String(currentData.pressure, 2) + ",";
  payload += "\"bme280_valid\":" + String(currentData.bme280_valid ? "true" : "false") + ",";
  payload += "\"valid\":" + String(currentData.valid ? "true" : "false");
  payload += "}";

  Serial.println("Sending data to Armbian hub: " + url);
  Serial.println("Payload: " + payload);



  int httpResponseCode = http.POST(payload);

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("Armbian hub response (" + String(httpResponseCode) + "): " + response);
  } else {
    Serial.println("Error sending to Armbian hub: " + String(httpResponseCode));
  }

  http.end();
}

void sendToFirebaseRealtime() {
  if (!currentData.valid) {
    Serial.println("No valid data to send to Firebase");
    return;
  }

  // Create JSON object using Firebase SDK
  FirebaseJson json;

  // Add timestamp and device info
  time_t unixTimestamp = getCurrentUnixTime();
  String timeString = getCurrentTimeString();
  json.add("timestamp", (int)unixTimestamp);
  json.add("submission_time", timeString);
  json.add("device_id", String(DEVICE_HOSTNAME));

  // Add PM sensor data
  json.add("pm1_0", currentData.pm1_0_atm);
  json.add("pm2_5", currentData.pm2_5_atm);
  json.add("pm10", currentData.pm10_atm);
  json.add("particles_0_3", currentData.particles_0_3);
  json.add("particles_0_5", currentData.particles_0_5);
  json.add("particles_1_0", currentData.particles_1_0);
  json.add("particles_2_5", currentData.particles_2_5);
  json.add("particles_5_0", currentData.particles_5_0);
  json.add("particles_10", currentData.particles_10);

  // Add CO2 data
  json.add("co2_ppm", currentData.co2_ppm);
  json.add("co2_valid", currentData.co2_valid);

  // Add BME280 data
  json.add("temperature", currentData.temperature);
  json.add("humidity", currentData.humidity);
  json.add("pressure", currentData.pressure);
  json.add("bme280_valid", currentData.bme280_valid);

  json.add("valid", currentData.valid);

  // Send to Firebase Realtime Database using SDK
  String path = "/air-quality/" + String(DEVICE_HOSTNAME);

  Serial.println("🔥 Sending data to Firebase: " + path);

  if (Firebase.RTDB.setJSON(&fbdo, path.c_str(), &json)) {
    Serial.println("✅ Firebase write successful!");
    Serial.println("📍 Path: " + fbdo.dataPath());
    Serial.println("📊 Type: " + fbdo.dataType());
  } else {
    Serial.println("❌ Firebase write failed!");
    Serial.println("🔍 Reason: " + fbdo.errorReason());
  }
}

// Read CO2 data from MH-Z19C PWM output
bool readCO2Data() {
  #if ENABLE_CO2_SENSOR
  static unsigned long lastValidReading = 0;

  Serial.printf("CO2: Reading PWM signal from pin D6 (GPIO%d)...\n", CO2_PWM_PIN);

  // Check if pin is properly configured
  int pinState = digitalRead(CO2_PWM_PIN);
  Serial.printf("CO2: Pin state before reading: %d\n", pinState);

  // Read PWM signal with longer timeout for debugging
  unsigned long th = pulseIn(CO2_PWM_PIN, HIGH, 3000000);  // High time (max 3 seconds timeout)

  if (th == 0) {
    // No pulse detected - try reading LOW pulse as well for debugging
    unsigned long tl_test = pulseIn(CO2_PWM_PIN, LOW, 1000000);
    Serial.printf("CO2: No HIGH pulse detected. LOW pulse test: %lu us\n", tl_test);
    Serial.println("CO2: No PWM signal detected on D6");
    currentData.co2_valid = false;
    return false;
  }

  // Calculate CO2 concentration using MH-Z19C PWM formula
  unsigned long tl = 1004000 - th;  // Low time (cycle ~1.004s)

  Serial.printf("CO2: PWM timing - HIGH: %lu us, LOW: %lu us, Total: %lu us\n", th, tl, th + tl);

  // Validate pulse timing (should be reasonable)
  if (th < 2000 || th > 1000000 || tl < 4000) {
    Serial.printf("CO2: Invalid PWM timing - HIGH: %lu us, LOW: %lu us\n", th, tl);
    currentData.co2_valid = false;
    return false;
  }

  // Calculate PPM using standard MH-Z19C formula
  long ppm = 5000 * (th - 2000) / (th + tl - 4000);

  // Validate PPM range (should be 400-5000 ppm for normal conditions)
  if (ppm < 300 || ppm > 10000) {
    Serial.println("CO2: PPM out of range: " + String(ppm));
    currentData.co2_valid = false;
    return false;
  }

  // Update global data
  currentData.co2_ppm = (uint16_t)ppm;
  currentData.co2_valid = true;
  lastValidReading = millis();

  Serial.println("CO2: " + String(ppm) + " ppm (PWM: " + String(th) + "μs)");
  return true;

  #else
  currentData.co2_valid = false;
  return false;
  #endif
}

// NTP Time Functions
void initializeNTP() {
  Serial.println("Initializing NTP time synchronization...");

  // Configure NTP with timezone offset
  configTime(TIMEZONE_OFFSET_HOURS * 3600, DAYLIGHT_OFFSET_SEC,
             NTP_SERVER1, NTP_SERVER2, NTP_SERVER3);

  Serial.print("Waiting for NTP time sync");
  time_t now = time(nullptr);
  int attempts = 0;
  while (now < 8 * 3600 * 2 && attempts < 30) { // Wait until we have a valid time (after year 1970)
    delay(1000);
    Serial.print(".");
    now = time(nullptr);
    attempts++;
  }

  if (now > 8 * 3600 * 2) {
    timeInitialized = true;
    lastNTPUpdate = millis();
    Serial.println();
    Serial.println("NTP time synchronized successfully!");
    Serial.println("Current time: " + getCurrentTimeString());
  } else {
    Serial.println();
    Serial.println("Failed to sync NTP time. Will retry later.");
    timeInitialized = false;
  }
}

void updateNTPTime() {
  // Update NTP time periodically
  if (millis() - lastNTPUpdate > NTP_UPDATE_INTERVAL) {
    if (!timeInitialized) {
      // Retry initialization if it failed before
      initializeNTP();
    } else {
      // Just update the time
      Serial.println("Updating NTP time...");
      configTime(TIMEZONE_OFFSET_HOURS * 3600, DAYLIGHT_OFFSET_SEC,
                 NTP_SERVER1, NTP_SERVER2, NTP_SERVER3);
      lastNTPUpdate = millis();
      Serial.println("NTP time updated: " + getCurrentTimeString());
    }
  }
}

time_t getCurrentUnixTime() {
  if (!timeInitialized) {
    // Fallback to millis-based timestamp if NTP is not available
    return millis() / 1000;
  }
  return time(nullptr);
}

String getCurrentTimeString() {
  if (!timeInitialized) {
    return "Time not synchronized";
  }

  time_t now = time(nullptr);
  struct tm* timeinfo = localtime(&now);

  char timeStr[64];
  // Use ISO format with T character for consistency with data collector
  strftime(timeStr, sizeof(timeStr), "%Y-%m-%dT%H:%M:%S %Z", timeinfo);
  return String(timeStr);
}

// BME280 Functions
void initializeBME280() {
  Serial.println("Initializing BME280 sensor...");


  // Initialize I2C with custom pins
  Wire.begin(BME280_SDA_PIN, BME280_SCL_PIN);




  // Try to initialize BME280
  if (!bme.begin(BME280_I2C_ADDRESS)) {
    Serial.println("Could not find a valid BME280 sensor, check wiring!");
    Serial.println("Trying alternative I2C address 0x77...");

    if (!bme.begin(0x77)) {
      Serial.println("BME280 sensor not found at 0x77 either!");
      Serial.println("BME280 will be disabled.");
      return;
    }
  }

  Serial.println("BME280 sensor initialized successfully!");
  Serial.print("BME280 I2C address: 0x");
  Serial.println(BME280_I2C_ADDRESS, HEX);

  Serial.println("BME280 sensor initialized successfully!");

  // Configure BME280 settings for indoor monitoring
  bme.setSampling(Adafruit_BME280::MODE_FORCED,
                  Adafruit_BME280::SAMPLING_X2, // temperature - higher sampling for accuracy
                  Adafruit_BME280::SAMPLING_X2, // pressure - higher sampling for accuracy
                  Adafruit_BME280::SAMPLING_X2, // humidity - higher sampling for accuracy
                  Adafruit_BME280::FILTER_X2);  // Enable filter to reduce noise



  // Take initial reading
  readBME280Data();
}

bool readBME280Data() {
  #if !ENABLE_BME280_SENSOR
  currentData.bme280_valid = false;
  return false;
  #endif

  // Force a reading
  bme.takeForcedMeasurement();

  // Read temperature, humidity, and pressure
  float temp_raw = bme.readTemperature();
  float humidity_raw = bme.readHumidity();
  float pressure_raw = bme.readPressure() / 100.0F; // Convert Pa to hPa

  // Apply calibration offsets from config
  float temp = temp_raw + config.bme280_temp_offset;
  float humidity = humidity_raw + config.bme280_humidity_offset;
  float pressure = pressure_raw + config.bme280_pressure_offset;

  // Ensure humidity stays within valid range (0-100%)
  if (humidity < 0) humidity = 0;
  if (humidity > 100) humidity = 100;

  // Check if readings are valid and realistic
  if (isnan(temp) || isnan(humidity) || isnan(pressure)) {
    Serial.println("Failed to read from BME280 sensor!");
    currentData.bme280_valid = false;
    return false;
  }

  // Check for impossible/corrupted readings
  if (temp < -40 || temp > 85 || pressure < 300 || pressure > 1200) {
    Serial.println("BME280 readings are corrupted/impossible!");
    currentData.bme280_valid = false;
    return false;
  }

  // Update current data
  currentData.temperature = temp;
  currentData.humidity = humidity;
  currentData.pressure = pressure;
  currentData.bme280_valid = true;

  Serial.printf("BME280 - Temperature: %.2f°C, Humidity: %.2f%%, Pressure: %.2f hPa\n",
                temp, humidity, pressure);





  return true;
}

// Load configuration from EEPROM
void loadConfig() {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, config);

  if (config.version != CONFIG_VERSION) {
    // Initialize with default values
    config.version = CONFIG_VERSION;
    strcpy(config.wifi_ssid, WIFI_SSID);
    strcpy(config.wifi_password, WIFI_PASSWORD);
    strcpy(config.device_hostname, DEVICE_HOSTNAME);
    config.bme280_temp_offset = BME280_TEMP_OFFSET;
    config.bme280_humidity_offset = BME280_HUMIDITY_OFFSET;
    config.bme280_pressure_offset = BME280_PRESSURE_OFFSET;
    strcpy(config.armbian_host, ARMBIAN_HUB_HOST);
    config.armbian_port = ARMBIAN_HUB_PORT;
    strcpy(config.firebase_host, FIREBASE_HOST);
    config.timezone_offset = TIMEZONE_OFFSET_HOURS;
    config.firebase_interval = FIREBASE_SEND_INTERVAL;
    config.armbian_interval = ARMBIAN_SEND_INTERVAL;
    config.use_24hour_format = true;  // Default to 24-hour format
    saveConfig();
  }
}

// Save configuration to EEPROM
void saveConfig() {
  EEPROM.put(0, config);
  EEPROM.commit();
}

// Web handler for config page
void handleConfig() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<title>ESP8266 Configuration</title>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; margin: 20px; background: #f5f5f5; }";
  html += ".container { max-width: 800px; margin: 0 auto; background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }";
  html += ".header { background: #667eea; color: white; padding: 15px; border-radius: 8px; margin-bottom: 20px; text-align: center; }";
  html += ".section { margin-bottom: 25px; padding: 15px; border: 1px solid #ddd; border-radius: 8px; }";
  html += ".section h3 { margin-top: 0; color: #333; border-bottom: 2px solid #667eea; padding-bottom: 5px; }";
  html += ".form-group { margin-bottom: 15px; }";
  html += "label { display: block; margin-bottom: 5px; font-weight: bold; color: #555; }";
  html += "input[type='text'], input[type='password'], input[type='number'] { width: 100%; padding: 8px; border: 1px solid #ddd; border-radius: 4px; box-sizing: border-box; }";
  html += ".btn { background: #667eea; color: white; padding: 12px 24px; border: none; border-radius: 4px; cursor: pointer; margin-right: 10px; }";
  html += ".btn:hover { background: #5a6fd8; }";
  html += ".btn-secondary { background: #6c757d; }";
  html += ".btn-secondary:hover { background: #5a6268; }";
  html += ".current-value { color: #666; font-size: 0.9em; margin-top: 2px; }";
  html += "</style></head><body>";

  html += "<div class='container'>";
  html += "<div class='header'>";
  html += "<h1>⚙️ ESP8266 Configuration</h1>";
  html += "</div>";

  html += "<form method='POST' action='/config/save'>";

  // WiFi Configuration Section
  html += "<div class='section'>";
  html += "<h3>📶 WiFi Configuration</h3>";
  html += "<div class='form-group'>";
  html += "<label for='wifi_ssid'>WiFi SSID:</label>";
  html += "<input type='text' id='wifi_ssid' name='wifi_ssid' value='" + String(config.wifi_ssid) + "' maxlength='31'>";
  html += "<div class='current-value'>Current: " + String(config.wifi_ssid) + "</div>";
  html += "</div>";
  html += "<div class='form-group'>";
  html += "<label for='wifi_password'>WiFi Password:</label>";
  html += "<input type='password' id='wifi_password' name='wifi_password' value='" + String(config.wifi_password) + "' maxlength='63'>";
  html += "<div class='current-value'>Current: " + String(strlen(config.wifi_password) > 0 ? "••••••••" : "Not set") + "</div>";
  html += "</div>";
  html += "<div class='form-group'>";
  html += "<label for='device_hostname'>Device Hostname:</label>";
  html += "<input type='text' id='device_hostname' name='device_hostname' value='" + String(config.device_hostname) + "' maxlength='31'>";
  html += "<div class='current-value'>Current: " + String(config.device_hostname) + "</div>";
  html += "</div>";
  html += "</div>";

  // BME280 Calibration Section
  html += "<div class='section'>";
  html += "<h3>🌡️ BME280 Sensor Calibration</h3>";
  html += "<div class='form-group'>";
  html += "<label for='temp_offset'>Temperature Offset (°C):</label>";
  html += "<input type='number' step='0.1' id='temp_offset' name='temp_offset' value='" + String(config.bme280_temp_offset, 1) + "'>";
  html += "<div class='current-value'>Current: " + String(config.bme280_temp_offset, 1) + "°C (negative = subtract from reading)</div>";
  html += "</div>";
  html += "<div class='form-group'>";
  html += "<label for='humidity_offset'>Humidity Offset (%):</label>";
  html += "<input type='number' step='0.1' id='humidity_offset' name='humidity_offset' value='" + String(config.bme280_humidity_offset, 1) + "'>";
  html += "<div class='current-value'>Current: " + String(config.bme280_humidity_offset, 1) + "% (negative = subtract from reading)</div>";
  html += "</div>";
  html += "<div class='form-group'>";
  html += "<label for='pressure_offset'>Pressure Offset (hPa):</label>";
  html += "<input type='number' step='0.1' id='pressure_offset' name='pressure_offset' value='" + String(config.bme280_pressure_offset, 1) + "'>";
  html += "<div class='current-value'>Current: " + String(config.bme280_pressure_offset, 1) + " hPa</div>";
  html += "</div>";
  html += "</div>";

  // OLED Display Configuration Section
  html += "<div class='section'>";
  html += "<h3>🖥️ OLED Display Configuration</h3>";
  html += "<div class='form-group'>";
  html += "<label for='time_format'>Time Format:</label>";
  html += "<select id='time_format' name='time_format'>";
  html += "<option value='24'" + String(config.use_24hour_format ? " selected" : "") + ">24-hour (HH:MM)</option>";
  html += "<option value='12'" + String(!config.use_24hour_format ? " selected" : "") + ">12-hour (HH:MM AM/PM)</option>";
  html += "</select>";
  html += "<div class='current-value'>Current: " + String(config.use_24hour_format ? "24-hour format" : "12-hour format") + "</div>";
  html += "</div>";
  html += "</div>";

  html += "<div class='form-group'>";
  html += "<button type='submit' class='btn'>💾 Save Configuration</button>";
  html += "<button type='button' class='btn btn-secondary' onclick='location.href=\"/\"'>🏠 Back to Main</button>";
  html += "</div>";

  html += "</form>";
  html += "</div>";
  html += "</body></html>";

  server.send(200, "text/html", html);
}

// Web handler for saving config
void handleConfigSave() {
  if (server.hasArg("wifi_ssid")) {
    strncpy(config.wifi_ssid, server.arg("wifi_ssid").c_str(), sizeof(config.wifi_ssid) - 1);
    config.wifi_ssid[sizeof(config.wifi_ssid) - 1] = '\0';
  }

  if (server.hasArg("wifi_password")) {
    strncpy(config.wifi_password, server.arg("wifi_password").c_str(), sizeof(config.wifi_password) - 1);
    config.wifi_password[sizeof(config.wifi_password) - 1] = '\0';
  }

  if (server.hasArg("device_hostname")) {
    strncpy(config.device_hostname, server.arg("device_hostname").c_str(), sizeof(config.device_hostname) - 1);
    config.device_hostname[sizeof(config.device_hostname) - 1] = '\0';
  }

  if (server.hasArg("temp_offset")) {
    config.bme280_temp_offset = server.arg("temp_offset").toFloat();
  }

  if (server.hasArg("humidity_offset")) {
    config.bme280_humidity_offset = server.arg("humidity_offset").toFloat();
  }

  if (server.hasArg("pressure_offset")) {
    config.bme280_pressure_offset = server.arg("pressure_offset").toFloat();
  }

  if (server.hasArg("time_format")) {
    config.use_24hour_format = (server.arg("time_format") == "24");
  }

  saveConfig();

  // Send success response
  String html = "<!DOCTYPE html><html><head>";
  html += "<title>Configuration Saved</title>";
  html += "<meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<meta http-equiv='refresh' content='3;url=/'>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; margin: 20px; background: #f5f5f5; text-align: center; }";
  html += ".container { max-width: 600px; margin: 50px auto; background: white; padding: 30px; border-radius: 8px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }";
  html += ".success { color: #28a745; font-size: 1.2em; margin-bottom: 20px; }";
  html += ".warning { color: #dc3545; font-size: 1.1em; margin-bottom: 20px; }";
  html += "</style></head><body>";

  html += "<div class='container'>";
  html += "<h1>✅ Configuration Saved Successfully!</h1>";
  html += "<div class='success'>Your settings have been saved to EEPROM.</div>";
  html += "<div class='warning'>⚠️ Note: WiFi changes require a restart to take effect.</div>";
  html += "<p>You will be redirected to the main page in 3 seconds...</p>";
  html += "<p><a href='/'>Click here if not redirected automatically</a></p>";
  html += "</div>";
  html += "</body></html>";

  server.send(200, "text/html", html);
}


