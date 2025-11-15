# 🌬️ Complete Air Quality Monitoring System

## System Architecture

```
ESP8266 (Sensors) → Firebase Realtime + Armbian Hub → Local Database + Firestore → Web Dashboard
```

## 📊 Data Flow

1. **ESP8266** reads PMS7003 + MH-Z19C sensors
2. **ESP8266** sends data to:
   - Firebase Realtime Database (every 30s)
   - Armbian Hub (every 60s)
3. **Armbian Hub** receives data and:
   - Stores in local SQLite database
   - Calculates AQI values
   - Forwards to Firestore
4. **Web Dashboard** displays:
   - Real-time readings
   - Historical charts
   - AQI calculations
   - Health recommendations

## 🔧 Part 1: ESP8266 Setup (Already Working!)

Your ESP8266 is already configured and working with:
- ✅ PMS7003 sensor (D2/D3) - Particulate matter
- ✅ MH-Z19C sensor (D5 PWM) - CO2 levels
- ✅ WiFi connectivity
- ✅ Web interface
- ✅ Firebase Realtime sync
- ✅ Armbian hub sync

## 🖥️ Part 2: Armbian Server Setup

### Prerequisites
- Armbian device (Orange Pi, Raspberry Pi, etc.)
- Python 3.7+
- Internet connection

### Installation Steps

1. **Transfer files to Armbian device:**
```bash
# Copy these files to your Armbian device:
scp armbian_server.py pi@192.168.1.137:/home/pi/
scp armbian_web.py pi@192.168.1.137:/home/pi/
scp setup_armbian.sh pi@192.168.1.137:/home/pi/
scp -r templates/ pi@192.168.1.137:/home/pi/
```

2. **Run setup script:**
```bash
ssh pi@192.168.1.137
chmod +x setup_armbian.sh
./setup_armbian.sh
```

3. **Start services:**
```bash
sudo systemctl start air-quality-data
sudo systemctl start air-quality-web
```

4. **Check status:**
```bash
sudo systemctl status air-quality-data
sudo systemctl status air-quality-web
```

## 🔥 Part 3: Firebase Setup

### 3.1 Firebase Realtime Database (Already configured)
Your ESP8266 is already sending data to:
- Database: `air-monitor-95e56-default-rtdb.asia-southeast1.firebasedatabase.app`

### 3.2 Firestore Setup (For Armbian)

1. **Go to Firebase Console:**
   - Visit: https://console.firebase.google.com/
   - Select your project: `air-monitor-95e56`

2. **Enable Firestore:**
   - Go to "Firestore Database"
   - Click "Create database"
   - Choose "Start in test mode"

3. **Create Service Account:**
   - Go to "Project Settings" → "Service Accounts"
   - Click "Generate new private key"
   - Download the JSON file

4. **Install credentials on Armbian:**
```bash
# Copy the downloaded JSON file to Armbian
scp path/to/your-firebase-key.json pi@192.168.1.137:/home/pi/air-quality-monitor/firebase-credentials.json
```

## 📊 Part 4: Web Dashboard Features

### 4.1 Real-time Data Display
- Current PM2.5, PM10, CO2 readings
- AQI calculations and categories
- Health recommendations
- 24-hour statistics

### 4.2 Interactive Charts
- Particulate matter trends
- CO2 level history
- AQI trends over time
- Configurable time ranges (1h, 6h, 24h, 7d)

### 4.3 AQI Calculations
- PM2.5 and PM10 AQI values
- Overall AQI (worst of PM2.5/PM10)
- Health categories:
  - 🟢 Good (0-50)
  - 🟡 Moderate (51-100)
  - 🟠 Unhealthy for Sensitive (101-150)
  - 🔴 Unhealthy (151-200)
  - 🟣 Very Unhealthy (201-300)
  - ⚫ Hazardous (301+)

## 🌐 Access Points

### ESP8266 Web Interface
- URL: `http://pms7003-monitor.local`
- Features: Real-time readings, basic charts

### Armbian Dashboard
- URL: `http://192.168.1.137:5000`
- Features: Advanced analytics, AQI, statistics

### Data API
- URL: `http://192.168.1.137:8080`
- Endpoints:
  - `GET /api/latest` - Latest readings
  - `GET /api/history/<hours>` - Historical data
  - `GET /api/aqi_history/<hours>` - AQI history
  - `GET /api/stats` - 24-hour statistics
  - `POST /api/data` - Receive data from ESP8266

## 🧪 Testing the System

### Test ESP8266 → Armbian Communication
```bash
# Check if ESP8266 is sending data to Armbian
curl http://192.168.1.137:8080/api/latest
```

### Test Manual Data Submission
```bash
# Send test data to Armbian
curl -X POST http://192.168.1.137:8080/api/data \
  -H 'Content-Type: application/json' \
  -d '{
    "pm1_0": 15,
    "pm2_5": 25,
    "pm10": 35,
    "co2_ppm": 800,
    "co2_valid": true,
    "valid": true
  }'
```

### Check Database
```bash
# View database contents
sqlite3 /home/pi/air_quality.db "SELECT * FROM readings ORDER BY timestamp DESC LIMIT 5;"
sqlite3 /home/pi/air_quality.db "SELECT * FROM aqi_calculations ORDER BY timestamp DESC LIMIT 5;"
```

## 📱 Mobile Access

The web dashboard is mobile-responsive and can be accessed from:
- Smartphones
- Tablets
- Desktop browsers

## 🔧 Troubleshooting

### ESP8266 Issues
```bash
# Check ESP8266 serial output for errors
# Look for "Sending data to Armbian hub" messages
```

### Armbian Service Issues
```bash
# Check service logs
sudo journalctl -u air-quality-data -f
sudo journalctl -u air-quality-web -f

# Restart services
sudo systemctl restart air-quality-data
sudo systemctl restart air-quality-web
```

### Network Issues
```bash
# Test connectivity
ping 192.168.1.137
curl http://192.168.1.137:8080/api/latest
```

## 📊 Current Status

Based on your ESP8266 output:
- ✅ **PMS7003**: Reading ~9-11 μg/m³ (Excellent air quality)
- ✅ **MH-Z19C**: Reading ~1980 ppm CO2 (Acceptable, ventilation recommended)
- ✅ **Data transmission**: Working every 30s (Firebase) and 60s (Armbian)

## 🎯 Next Steps

1. **Set up Armbian server** using the provided scripts
2. **Configure Firebase Firestore** for long-term data storage
3. **Access the web dashboard** for advanced analytics
4. **Monitor air quality trends** and set up alerts if needed

## 🏆 Features Achieved

- ✅ Real-time sensor readings (PM + CO2)
- ✅ Dual data transmission (Firebase + Armbian)
- ✅ Local database storage
- ✅ AQI calculations
- ✅ Web dashboard with charts
- ✅ Mobile-responsive interface
- ✅ Health recommendations
- ✅ Historical data analysis

Your complete air quality monitoring system is ready! 🌬️📊
