# ESP8266 Air Quality Monitoring System

A comprehensive IoT air quality monitoring system with ESP8266, multiple sensors, OLED display, Firebase cloud sync, and Flutter mobile app.

## 🌟 Features

### ESP8266 Firmware
- **Multi-Sensor Support**: PMS7003 (PM2.5/PM10), MH-Z19C (CO2), BME280 (Temperature/Humidity/Pressure)
- **OLED Display**: 128x64 SSD1306 display with clock-style interface showing time, date (including Chinese lunar calendar), and scrolling sensor data
- **Web Interface**: Responsive web dashboard accessible via local network
- **Firebase Sync**: Real-time data synchronization to Firebase Realtime Database every 5 minutes
- **OTA Updates**: Over-the-air firmware updates for easy maintenance
- **NTP Time Sync**: Automatic time synchronization with configurable timezone
- **Web Configuration**: Runtime configuration via web interface (time format, display settings)

### Mobile App (Flutter)
- Cross-platform mobile app (Android/iOS) for monitoring air quality data
- Real-time Firebase integration
- Historical data visualization
- AQI classification with color coding

### Server Components
- **Armbian Data Hub**: Python-based data collection and storage server
- **Home Assistant Integration**: Custom components for smart home automation
- **Xiaozhi AI Integration**: Voice assistant integration via MCP (Model Context Protocol)

## 📦 Hardware Requirements

### ESP8266 Module
- **ESP8266 D1 Mini** (or compatible)
- **PMS7003** Air Quality Sensor (PM2.5, PM10)
- **MH-Z19C** CO2 Sensor (optional)
- **BME280** Temperature/Humidity/Pressure Sensor (optional)
- **SSD1306 OLED Display** 128x64 I2C (optional)
- Jumper wires and breadboard

### Wiring Diagram

```
PMS7003 Sensor:
  VCC  -> 5V
  GND  -> GND
  TX   -> D2 (GPIO4)
  RX   -> D3 (GPIO0)

MH-Z19C CO2 Sensor (PWM Mode):
  VCC  -> 5V
  GND  -> GND
  PWM  -> D6 (GPIO12)

BME280 Sensor (I2C):
  VCC  -> 3.3V
  GND  -> GND
  SDA  -> D4 (GPIO2)
  SCL  -> D1 (GPIO5)

SSD1306 OLED Display (I2C - shares bus with BME280):
  VCC  -> 3.3V
  GND  -> GND
  SDA  -> D4 (GPIO2)
  SCL  -> D1 (GPIO5)
```

## 🚀 Quick Start

### 1. Clone the Repository

```bash
git clone https://github.com/YOUR_USERNAME/ESP8266-PMS7003.git
cd ESP8266-PMS7003
```

### 2. Configure Credentials

Copy the template files and fill in your credentials:

```bash
# ESP8266 Configuration
cp src/config.cpp.template src/config.cpp
cp include/config.h.template include/config.h

# Edit the files and add your WiFi credentials and Firebase config
nano src/config.cpp
nano include/config.h
```

**Important**: Never commit the actual `config.cpp` and `config.h` files with your credentials!

### 3. Install PlatformIO

```bash
# Install PlatformIO CLI
pip install platformio

# Or use PlatformIO IDE extension for VSCode
```

### 4. Build and Upload

```bash
# Build the firmware
pio run

# Upload via USB
pio run --target upload

# Or upload via OTA (after first upload)
pio run --target upload --upload-port pms7003-monitor.local
```

## 📱 Mobile App Setup

See [mobile-app/README.md](mobile-app/README.md) for Flutter app setup instructions.

## 🔧 Configuration

### WiFi Settings
Edit `src/config.cpp`:
```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* DEVICE_HOSTNAME = "pms7003-monitor";
```

### Firebase Settings
Edit `include/config.h`:
```cpp
#define FIREBASE_HOST "YOUR_PROJECT_ID.firebaseio.com"
#define FIREBASE_AUTH "YOUR_FIREBASE_DATABASE_SECRET"
```

### OTA Settings
Edit `platformio.ini`:
```ini
upload_port = pms7003-monitor.local
upload_flags =
    --port=8266
    --auth=YOUR_OTA_PASSWORD
```

## 🌐 Web Interface

Access the web interface at:
- `http://pms7003-monitor.local` (via mDNS)
- `http://[ESP8266_IP_ADDRESS]` (via IP)

Features:
- Real-time sensor data display
- AQI classification with color coding
- Configuration page for runtime settings
- Responsive design for mobile devices

## 📊 Air Quality Index (AQI) Levels

| AQI Range | Level | Color | Description |
|-----------|-------|-------|-------------|
| 0-50 | Good | 🟢 Green | Air quality is satisfactory |
| 51-100 | Moderate | 🟡 Yellow | Air quality is acceptable |
| 101-150 | Unhealthy for Sensitive Groups | 🟠 Orange | Sensitive people may experience symptoms |
| 151-200 | Unhealthy | 🔴 Red | Everyone may experience symptoms |
| 201-300 | Very Unhealthy | 🟣 Purple | Health alert |
| 301+ | Hazardous | 🟤 Maroon | Emergency conditions |

## API Endpoints

The device provides a simple REST API:

- `GET /` - Main web interface
- `GET /data` - JSON data endpoint
- `GET /style.css` - CSS stylesheet

### JSON Data Format

```json
{
  "pm1_0": 10,
  "pm2_5": 15,
  "pm10": 20,
  "particles_0_3": 1500,
  "particles_0_5": 800,
  "particles_1_0": 300,
  "particles_2_5": 100,
  "particles_5_0": 50,
  "particles_10": 10,
  "valid": true
}
```

## 🔍 Troubleshooting

### Serial Monitor Shows No Output
1. Check baud rate is set to **115200**
2. Verify USB cable supports data transfer
3. Try pressing the reset button on ESP8266

### Cannot Connect to WiFi
1. Verify WiFi credentials in `src/config.cpp`
2. Ensure WiFi network is 2.4GHz (ESP8266 doesn't support 5GHz)
3. Check Serial Monitor for connection status

### PMS7003 Shows No Data
1. Verify wiring connections (TX/RX are crossed)
2. Check power supply (requires stable 5V)
3. Wait 30 seconds for sensor warmup

### Firebase Sync Not Working
1. Verify Firebase credentials in `include/config.h`
2. Check Firebase Realtime Database rules
3. Ensure device has internet access
4. Check Serial Monitor for Firebase connection status

### OLED Display Not Working
1. Verify I2C address (0x3C or 0x3D)
2. Check I2C wiring (SDA/SCL)
3. Ensure display shares I2C bus correctly with BME280

## 📚 Documentation

- [Complete Setup Guide](README_COMPLETE_SETUP.md)
- [OLED Display Design](OLED_CLOCK_DISPLAY_DESIGN.md)
- [Firebase Setup](FIREBASE_SETUP_CHECKLIST.md)
- [OTA Deployment](OTA_DEPLOYMENT_GUIDE.md)
- [Armbian Server Setup](ARMBIAN_SETUP_GUIDE.md)
- [Mobile App Features](mobile_features.md)

## 🏗️ Project Structure

```
ESP8266-PMS7003/
├── src/                    # ESP8266 firmware source code
│   ├── main.cpp           # Main application code
│   ├── oled_display.cpp   # OLED display implementation
│   └── config.cpp         # Configuration (not tracked - use template)
├── include/               # Header files
│   ├── config.h          # Configuration header (not tracked - use template)
│   ├── oled_display.h    # OLED display header
│   ├── web_content.h     # Web interface HTML
│   └── web_styles.h      # Web interface CSS
├── mobile-app/           # Flutter mobile application
├── services/             # Server-side services
│   ├── mcp-server/       # MCP server for Xiaozhi AI
│   └── xiaozhi-mcp-server/
├── platformio.ini        # PlatformIO configuration
└── README.md            # This file
```

## 🤝 Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

**Important**: Never commit files with real credentials!

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- PMS7003 sensor datasheet and protocol documentation
- ESP8266 Arduino Core community
- Firebase team for excellent IoT platform
- Adafruit for sensor libraries
- Air Quality Index calculation based on EPA standards

## 👤 Author

**ToanTM**

## 📝 Version History

- **v3.0.0** - Complete redesign with OLED clock display, Firebase sync, mobile app
- **v2.0.0** - Added multi-sensor support (CO2, BME280), OTA updates
- **v1.2.0** - Improved AQI calculation and color coding
- **v1.1.0** - Added web interface and mDNS support
- **v1.0.0** - Initial release with basic PM monitoring

## ⚠️ Security Notice

**NEVER commit the following files with real credentials:**
- `src/config.cpp`
- `include/config.h`
- `mobile-app/lib/firebase_options.dart`
- `mobile-app/android/app/google-services.json`
- `mobile-app/ios/Runner/GoogleService-Info.plist`

Always use the `.template` files as a starting point and add your credentials locally.

## 🔗 Related Projects

- [Armbian Data Hub](https://github.com/YOUR_USERNAME/armbian-data-hub) - Server-side data collection
- [Home Assistant Integration](https://github.com/YOUR_USERNAME/ha-air-quality) - Smart home integration

## 📧 Support

For issues and questions:
- Open an issue on GitHub
- Check existing documentation in the `docs/` folder
- Review troubleshooting section above
