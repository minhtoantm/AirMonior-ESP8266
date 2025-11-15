# ESP8266 Air Quality Monitor - Project Summary

## Overview

A comprehensive IoT air quality monitoring system built with ESP8266, featuring multiple sensors, OLED display, cloud synchronization, and mobile app integration.

## Key Features

### Hardware
- **ESP8266 D1 Mini** - Main microcontroller
- **PMS7003** - Particulate matter sensor (PM1.0, PM2.5, PM10)
- **MH-Z19C** - CO2 sensor (optional)
- **BME280** - Temperature, humidity, pressure sensor (optional)
- **SSD1306 OLED** - 128x64 display with clock interface (optional)

### Software
- **Real-time Monitoring** - Continuous sensor data collection
- **Web Dashboard** - Responsive web interface with AQI classification
- **Firebase Sync** - Cloud data backup every 5 minutes
- **OTA Updates** - Wireless firmware updates
- **NTP Time Sync** - Automatic time synchronization
- **Chinese Lunar Calendar** - Displayed on OLED with Gregorian date
- **Mobile App** - Flutter app for iOS/Android

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     ESP8266 D1 Mini                         │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐   │
│  │ PMS7003  │  │ MH-Z19C  │  │  BME280  │  │  OLED    │   │
│  │ PM Sensor│  │CO2 Sensor│  │Temp/Hum  │  │ Display  │   │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘   │
│         │            │             │             │          │
│         └────────────┴─────────────┴─────────────┘          │
│                          │                                  │
│                    ┌─────▼─────┐                           │
│                    │  Firmware  │                           │
│                    │  (C/C++)   │                           │
│                    └─────┬─────┘                           │
│                          │                                  │
└──────────────────────────┼──────────────────────────────────┘
                           │
            ┌──────────────┼──────────────┐
            │              │              │
       ┌────▼────┐    ┌───▼────┐    ┌───▼────┐
       │  WiFi   │    │Firebase│    │  Web   │
       │ Network │    │  Cloud │    │Browser │
       └────┬────┘    └───┬────┘    └────────┘
            │             │
       ┌────▼────┐   ┌────▼────┐
       │ Armbian │   │ Mobile  │
       │  Server │   │   App   │
       └─────────┘   └─────────┘
```

## Technology Stack

### Firmware (ESP8266)
- **Language**: C/C++ (Arduino framework)
- **Build System**: PlatformIO
- **Libraries**:
  - Adafruit SSD1306 (OLED display)
  - Adafruit BME280 (environmental sensor)
  - Firebase ESP8266 Client (cloud sync)
  - ESP8266WiFi, ESP8266WebServer, ESP8266mDNS
  - SoftwareSerial (sensor communication)

### Mobile App
- **Framework**: Flutter
- **Platform**: iOS, Android
- **Backend**: Firebase Realtime Database

### Server (Optional)
- **Platform**: Armbian (Orange Pi)
- **Services**: Docker containers
  - Python data collector
  - SQLite database
  - Web dashboard
  - Home Assistant integration
  - Xiaozhi AI MCP server

## Data Flow

1. **Sensor Reading** (every 2 seconds)
   - PMS7003 reads PM values via UART
   - MH-Z19C reads CO2 via PWM
   - BME280 reads temperature/humidity/pressure via I2C

2. **Local Display** (real-time)
   - OLED shows time, date, and scrolling sensor data
   - Web interface serves real-time JSON data

3. **Cloud Sync** (every 5 minutes)
   - Data sent to Firebase Realtime Database
   - Mobile app receives real-time updates
   - Armbian server pulls data for local storage

4. **Data Storage**
   - Firebase: Cloud backup with real-time sync
   - Armbian: Local SQLite database
   - Mobile app: Cached data for offline viewing

## Use Cases

### Home Air Quality Monitoring
- Track indoor air quality 24/7
- Receive alerts on poor air quality
- Historical data analysis
- Integration with smart home systems

### Office Environment
- Monitor CO2 levels for productivity
- Track temperature and humidity
- Ensure healthy working conditions

### Research and Education
- Collect environmental data
- Study air quality patterns
- Educational IoT project

## Performance

- **Update Rate**: 2 seconds (sensor reading)
- **Web Refresh**: 3 seconds (auto-update)
- **Firebase Sync**: 5 minutes (configurable)
- **Power Consumption**: ~200mA @ 5V
- **WiFi Range**: Standard ESP8266 range (~50m indoor)
- **Sensor Accuracy**:
  - PM2.5: ±10 µg/m³
  - CO2: ±50 ppm
  - Temperature: ±1°C
  - Humidity: ±3%

## Deployment Options

### Standalone Mode
- ESP8266 + sensors only
- Web interface for local access
- No cloud dependency

### Cloud-Connected Mode
- Firebase sync enabled
- Mobile app access
- Remote monitoring

### Full System Mode
- All sensors + OLED display
- Firebase cloud sync
- Armbian server for local storage
- Home Assistant integration
- Mobile app

## Future Enhancements

- [ ] Battery power support
- [ ] Solar panel integration
- [ ] Additional sensor support (VOC, formaldehyde)
- [ ] Machine learning for air quality prediction
- [ ] Multi-device support with central dashboard
- [ ] Alexa/Google Home integration
- [ ] Email/SMS alerts
- [ ] Data export (CSV, JSON)

## License

MIT License - See [LICENSE](LICENSE) file for details.

## Author

**ToanTM**

## Links

- [GitHub Repository](https://github.com/YOUR_USERNAME/ESP8266-PMS7003)
- [Setup Guide](SETUP.md)
- [Security Guidelines](SECURITY.md)
- [Documentation](README.md)

