# ESP8266 Air Quality Monitor - Setup Guide

This guide will walk you through setting up the ESP8266 Air Quality Monitor from scratch.

## Prerequisites

### Hardware
- ESP8266 D1 Mini (or compatible)
- PMS7003 Air Quality Sensor
- MH-Z19C CO2 Sensor (optional)
- BME280 Temperature/Humidity/Pressure Sensor (optional)
- SSD1306 OLED Display 128x64 I2C (optional)
- USB cable for programming
- Jumper wires
- Breadboard (optional)

### Software
- [PlatformIO](https://platformio.org/) or [PlatformIO IDE](https://platformio.org/platformio-ide)
- Git
- Text editor (VSCode recommended)

## Step 1: Clone the Repository

```bash
git clone https://github.com/YOUR_USERNAME/ESP8266-PMS7003.git
cd ESP8266-PMS7003
```

## Step 2: Configure WiFi and Credentials

### 2.1 Create Configuration Files

```bash
# Copy template files
cp src/config.cpp.template src/config.cpp
cp include/config.h.template include/config.h
```

### 2.2 Edit WiFi Credentials

Edit `src/config.cpp`:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";        // Replace with your WiFi name
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD"; // Replace with your WiFi password
const char* DEVICE_HOSTNAME = "pms7003-monitor";  // Change if desired
```

### 2.3 Configure Firebase (Optional)

If you want cloud sync, edit `include/config.h`:

```cpp
#define FIREBASE_HOST "YOUR_PROJECT_ID.firebaseio.com"
#define FIREBASE_AUTH "YOUR_FIREBASE_DATABASE_SECRET"
#define ENABLE_FIREBASE_SYNC true  // Set to false to disable
```

To get Firebase credentials:
1. Go to [Firebase Console](https://console.firebase.google.com/)
2. Create a new project or select existing
3. Go to Project Settings > Service Accounts
4. Generate new private key
5. Use the database URL and secret from the downloaded JSON

### 2.4 Configure OTA Password (Optional)

Edit `platformio.ini`:

```ini
upload_flags =
    --port=8266
    --auth=YOUR_OTA_PASSWORD  # Change this for security
```

## Step 3: Hardware Wiring

### Minimal Setup (PMS7003 only)

```
PMS7003    ESP8266 D1 Mini
--------   ---------------
VCC     -> 5V
GND     -> GND
TX      -> D2 (GPIO4)
RX      -> D3 (GPIO0)
```

### Full Setup (All Sensors + OLED)

```
PMS7003:
  VCC  -> 5V
  GND  -> GND
  TX   -> D2 (GPIO4)
  RX   -> D3 (GPIO0)

MH-Z19C CO2 Sensor:
  VCC  -> 5V
  GND  -> GND
  PWM  -> D6 (GPIO12)

BME280 (I2C):
  VCC  -> 3.3V
  GND  -> GND
  SDA  -> D4 (GPIO2)
  SCL  -> D1 (GPIO5)

SSD1306 OLED (I2C - shares bus with BME280):
  VCC  -> 3.3V
  GND  -> GND
  SDA  -> D4 (GPIO2)
  SCL  -> D1 (GPIO5)
```

**Important Notes:**
- PMS7003 TX connects to ESP8266 RX (D2)
- PMS7003 RX connects to ESP8266 TX (D3)
- BME280 and OLED share the same I2C bus
- Use 3.3V for I2C devices, 5V for PMS7003 and MH-Z19C

## Step 4: Install PlatformIO

### Option A: PlatformIO CLI

```bash
pip install platformio
```

### Option B: PlatformIO IDE (VSCode Extension)

1. Install [Visual Studio Code](https://code.visualstudio.com/)
2. Install PlatformIO IDE extension
3. Open the project folder in VSCode

## Step 5: Build and Upload

### First Upload (via USB)

```bash
# Build the firmware
pio run

# Upload via USB
pio run --target upload

# Monitor serial output
pio device monitor
```

### Subsequent Uploads (via OTA)

After the first upload, you can update wirelessly:

```bash
pio run --target upload --upload-port pms7003-monitor.local
```

## Step 6: Verify Operation

### Check Serial Monitor

Open serial monitor at 115200 baud. You should see:

```
🚀 ESP8266 Air Quality Monitor Starting...
📡 Connecting to WiFi: YOUR_SSID
✅ WiFi Connected!
📍 IP Address: 192.168.1.XXX
🌐 mDNS: http://pms7003-monitor.local
🔥 Firebase initialized successfully!
📊 Sensors initialized
```

### Access Web Interface

Open your browser and navigate to:
- `http://pms7003-monitor.local` (if mDNS is supported)
- `http://192.168.1.XXX` (use IP from serial monitor)

You should see the air quality dashboard with real-time data.

## Step 7: Optional - Mobile App Setup

See [mobile-app/README.md](mobile-app/README.md) for Flutter app setup.

## Troubleshooting

### Upload Failed
- Check USB cable (must support data transfer)
- Verify correct COM port selected
- Try pressing RESET button during upload

### WiFi Connection Failed
- Double-check SSID and password in `src/config.cpp`
- Ensure WiFi is 2.4GHz (ESP8266 doesn't support 5GHz)
- Check WiFi signal strength

### No Sensor Data
- Verify wiring connections
- Check power supply (PMS7003 needs stable 5V)
- Wait 30 seconds for sensor warmup
- Check serial monitor for error messages

### Firebase Not Working
- Verify Firebase credentials
- Check Firebase Realtime Database rules
- Ensure device has internet access

## Next Steps

- Configure OLED display settings via web interface
- Set up Firebase cloud sync
- Install mobile app for remote monitoring
- Set up Armbian server for data logging
- Integrate with Home Assistant

## Support

For issues and questions:
- Check [Troubleshooting Guide](README.md#troubleshooting)
- Open an issue on GitHub
- Review existing documentation

