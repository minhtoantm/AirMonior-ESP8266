# 🚀 Build and Upload Instructions with OLED Display

## 📋 **Prerequisites**
- PlatformIO installed (VS Code extension or CLI)
- ESP8266 D1 Mini connected via USB
- OLED display wired according to `OLED_WIRING_GUIDE.md`

## 🔧 **Build Process**

### **1. Install Dependencies**
```bash
# PlatformIO will automatically install:
# - Adafruit SSD1306 Library
# - Adafruit GFX Library
# - Adafruit BME280 Library
# - Adafruit Unified Sensor
```

### **2. Configure WiFi (if needed)**
Edit `include/config.h`:
```cpp
const char* WIFI_SSID = "YourWiFiName";
const char* WIFI_PASSWORD = "YourWiFiPassword";
```

### **3. Build Project**
```bash
# Using PlatformIO CLI
pio run

# Or in VS Code: Ctrl+Alt+B (Windows/Linux) or Cmd+Alt+B (Mac)
```

### **4. Upload to ESP8266**

#### **Option A: Serial Upload (First time)**
```bash
# Connect ESP8266 via USB cable
pio run --target upload --environment d1_mini_serial

# Or in VS Code: Use "d1_mini_serial" environment
```

#### **Option B: OTA Upload (After first upload)**
```bash
# Make sure ESP8266 is on same network
pio run --target upload --environment d1_mini

# Or in VS Code: Use "d1_mini" environment
```

## 🖥️ **Expected Boot Sequence**

### **1. Boot Screen (2 seconds)**
```
┌─────────────────────────┐
│      AIR MONITOR       │
│   ESP8266 + PMS7003    │
│  + MH-Z19C + BME280    │
│ ████████████████████   │
│    Initializing...     │
└─────────────────────────┘
```

### **2. Sensor Initialization**
```
┌─────────────────────────┐
│     SENSOR INIT        │
│       BME280           │
│     ✓ SUCCESS         │
│        ●●●            │ ← Sensor icon
└─────────────────────────┘
```

### **3. WiFi Connection**
```
┌─────────────────────────┐
│   CONNECTING WiFi      │
│   SSID: YourWiFi       │
│    Attempt: 3          │
│     ● ● ● ○ ○ ○        │ ← Animated dots
└─────────────────────────┘
```

### **4. WiFi Connected (3 seconds)**
```
┌─────────────────────────┐
│        ✓              │
│   WiFi Connected!      │
│    YourWiFiName        │
│   192.168.1.100        │
└─────────────────────────┘
```

### **5. System Ready (2 seconds)**
```
┌─────────────────────────┐
│    SYSTEM READY        │
│ Starting monitoring... │
│ 📶 ● ● ●              │ ← Status icons
└─────────────────────────┘
```

### **6. Data Display (Continuous)**
```
┌─────────────────────────┐
│ Air Monitor      📶    │
├─────────────────────────┤
│ PM2.5: 17.2    ug/m3   │
│ CO2: 445 ppm           │
│ T:27.3°C H:65%         │
│ PM1:15 PM10:20         │
│ PMS:OK CO2:OK BME:OK   │
└─────────────────────────┘
```

## 🔍 **Monitoring and Debugging**

### **Serial Monitor**
```bash
# View serial output
pio device monitor

# Or in VS Code: PlatformIO → Monitor
```

### **Expected Serial Output**
```
PMS7003 + MH-Z19C + BME280 Air Quality Monitor - PlatformIO
============================================================
Firmware compiled: Oct 13 2025 12:30:45

🖥️  Initializing OLED display...
✅ OLED: Display initialized successfully
🌡️  Initializing BME280 sensor...
✅ BME280: Sensor initialized successfully
Connecting to WiFi.......
Connected! IP address: 192.168.1.100
mDNS responder started: http://pms7003-monitor.local
OTA Ready
Web server started
Ready to read PMS7003 data...
```

## ⚠️ **Troubleshooting**

### **OLED Display Issues**

#### **Problem: Blank Display**
```
❌ OLED: SSD1306 allocation failed
```
**Solutions:**
1. Check power: Use 3.3V, not 5V
2. Check wiring: SCL→D1, SDA→D4
3. Try different I2C address in `config.h`:
   ```cpp
   #define OLED_I2C_ADDRESS 0x3D  // Try 0x3D instead of 0x3C
   ```

#### **Problem: Display Not Updating**
**Solutions:**
1. Check `ENABLE_OLED_DISPLAY` in `config.h`
2. Verify I2C connections
3. Check serial monitor for errors

### **WiFi Connection Issues**

#### **Problem: WiFi Timeout**
```
❌ WiFi connection timeout
```
**Solutions:**
1. Check WiFi credentials in `config.h`
2. Ensure 2.4GHz WiFi (ESP8266 doesn't support 5GHz)
3. Check WiFi signal strength

### **Sensor Issues**

#### **Problem: Sensor Initialization Failed**
**Solutions:**
1. **BME280**: Check I2C wiring and address
2. **PMS7003**: Check serial wiring (RX→D2, TX→D3)
3. **MH-Z19C**: Check PWM pin connection (D6)

### **Build Issues**

#### **Problem: Library Not Found**
```bash
# Clean and rebuild
pio run --target clean
pio run
```

#### **Problem: Upload Failed**
```bash
# For serial upload, ensure correct port
pio device list

# For OTA upload, ensure ESP8266 is on network
ping pms7003-monitor.local
```

## 🔧 **Configuration Options**

### **Display Settings**
In `include/config.h`:
```cpp
#define OLED_I2C_ADDRESS 0x3C    // Try 0x3D if 0x3C doesn't work
#define ENABLE_OLED_DISPLAY true // Set false to disable
```

### **Update Intervals**
In `src/main.cpp`:
```cpp
// Display update every 3 seconds (change as needed)
if (millis() - lastDisplayUpdate > 3000) {
```

### **Brightness Control**
In `setup()`:
```cpp
oledDisplay.setBrightness(128); // 0-255, default is ~128
```

## 📱 **Web Interface**
The web interface remains unchanged:
- **URL**: `http://pms7003-monitor.local` or `http://[IP_ADDRESS]`
- **Features**: Real-time data, charts, logs
- **Mobile-friendly**: Responsive design

## ✅ **Success Checklist**

- [ ] OLED shows boot screen on power-up
- [ ] WiFi connection progress displayed
- [ ] Sensor initialization status shown
- [ ] Data screen updates every 3 seconds
- [ ] All sensor readings displayed correctly
- [ ] Error messages shown for failed sensors
- [ ] Web interface accessible
- [ ] Serial monitor shows no errors

## 🎨 **Customization**

### **Custom Boot Message**
Edit `showBootScreen()` in `src/oled_display.cpp`

### **Different Data Layout**
Modify `showDataScreen()` in `src/oled_display.cpp`

### **Additional Screens**
Add new display states and functions

**Your ESP8266 Air Quality Monitor now has a beautiful OLED display showing real-time status and data!**
