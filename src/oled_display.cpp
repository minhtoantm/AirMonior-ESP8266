#include "oled_display.h"

// Global OLED instance
OLEDDisplay oledDisplay;

OLEDDisplay::OLEDDisplay() {
  display = nullptr;
  currentState = DISPLAY_BOOT;
  lastUpdate = 0;
  lastAnimation = 0;
  lastFooterScroll = 0;
  animationFrame = 0;
  footerScrollPosition = 0;
  displayInitialized = false;
}

OLEDDisplay::~OLEDDisplay() {
  if (display) {
    delete display;
  }
}

bool OLEDDisplay::begin() {
  #if ENABLE_OLED_DISPLAY
  
  // Initialize I2C with custom pins
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  
  // Create display instance
  display = new Adafruit_SSD1306(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);
  
  // Initialize display (try primary address first, then alternative)
  if (!display->begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) {
    // Try alternative address
    uint8_t altAddress = (OLED_I2C_ADDRESS == 0x3C) ? 0x3D : 0x3C;
    if (!display->begin(SSD1306_SWITCHCAPVCC, altAddress)) {
      Serial.println("❌ OLED: SSD1306 allocation failed");
      return false;
    }
  }
  
  // Initial setup
  display->clearDisplay();
  display->setTextColor(SSD1306_WHITE);
  display->setTextSize(1);
  display->setCursor(0, 0);
  
  displayInitialized = true;
  Serial.println("✅ OLED: Display initialized successfully");
  
  // Show boot screen
  showBootScreen();
  
  return true;
  
  #else
  Serial.println("⚠️  OLED: Display disabled in config");
  return false;
  #endif
}

void OLEDDisplay::clear() {
  if (!displayInitialized) return;
  display->clearDisplay();
}

void OLEDDisplay::update() {
  if (!displayInitialized) return;
  display->display();
}

void OLEDDisplay::setState(DisplayState state) {
  currentState = state;
  lastUpdate = millis();
}

void OLEDDisplay::drawWiFiIcon(int x, int y, int strength) {
  if (!displayInitialized) return;

  // Draw WiFi symbol with strength bars
  for (int i = 0; i < 4; i++) {
    if (i < strength) {
      display->fillRect(x + i * 3, y + (3 - i) * 2, 2, (i + 1) * 2, SSD1306_WHITE);
    } else {
      display->drawRect(x + i * 3, y + (3 - i) * 2, 2, (i + 1) * 2, SSD1306_WHITE);
    }
  }
}

void OLEDDisplay::drawSensorIcon(int x, int y, bool active) {
  if (!displayInitialized) return;

  // Draw sensor icon (circle with dot)
  if (active) {
    display->fillCircle(x + 4, y + 4, 4, SSD1306_WHITE);
    display->fillCircle(x + 4, y + 4, 2, SSD1306_BLACK);
  } else {
    display->drawCircle(x + 4, y + 4, 4, SSD1306_WHITE);
  }
}

void OLEDDisplay::centerText(String text, int y, int textSize) {
  if (!displayInitialized) return;

  display->setTextSize(textSize);
  int textWidth = text.length() * 6 * textSize; // Approximate character width
  int x = (OLED_WIDTH - textWidth) / 2;
  display->setCursor(x, y);
  display->print(text);
}



void OLEDDisplay::drawScrollingDots(int x, int y, int count) {
  if (!displayInitialized) return;
  
  // Animate dots
  unsigned long now = millis();
  if (now - lastAnimation > 500) {
    animationFrame = (animationFrame + 1) % (count + 1);
    lastAnimation = now;
  }
  
  for (int i = 0; i < count; i++) {
    if (i <= animationFrame) {
      display->fillCircle(x + i * 8, y, 2, SSD1306_WHITE);
    } else {
      display->drawCircle(x + i * 8, y, 2, SSD1306_WHITE);
    }
  }
}

void OLEDDisplay::showBootScreen() {
  if (!displayInitialized) return;

  clear();

  // Simple text-only boot screen
  display->setTextSize(1);
  display->setCursor(0, 10);
  display->println("AIR MONITOR");
  display->println();
  display->println("Initializing...");
  display->println("ESP8266 + PMS7003");
  display->println("MH-Z19C + BME280");

  update();
}

void OLEDDisplay::showWiFiConnecting(String ssid, int attempts) {
  if (!displayInitialized) return;

  clear();

  // Simple text display
  display->setTextSize(1);
  display->setCursor(0, 10);
  display->println("Connecting WiFi");
  display->println();
  display->print("SSID: ");
  display->println(ssid);
  display->println();
  display->print("Attempt: ");
  display->println(attempts);

  // Animated dots
  drawScrollingDots(40, 50, 6);

  update();
}

void OLEDDisplay::showWiFiConnected(String ssid, String ip) {
  if (!displayInitialized) return;

  clear();

  // Simple text display showing SSID
  display->setTextSize(1);
  display->setCursor(0, 10);
  display->println("WiFi Connected!");
  display->println();
  display->print("SSID: ");
  display->println(ssid);
  display->println();
  display->print("IP: ");
  display->println(ip);

  update();
}

void OLEDDisplay::showSensorInit(String sensor, bool success) {
  if (!displayInitialized) return;
  
  clear();
  
  centerText("SENSOR INIT", 8, 1);
  centerText(sensor, 20, 1);
  
  if (success) {
    centerText("✓ SUCCESS", 35, 1);
    drawSensorIcon(55, 45, true);
  } else {
    centerText("✗ FAILED", 35, 1);
    drawSensorIcon(55, 45, false);
  }
  
  update();
}

void OLEDDisplay::showReady() {
  if (!displayInitialized) return;

  clear();

  // Ready message
  centerText("SYSTEM READY", 20, 2);
  centerText("Starting monitoring...", 40, 1);

  // Status indicators
  drawWiFiIcon(10, 50, 4);
  drawSensorIcon(30, 50, true);
  drawSensorIcon(50, 50, true);
  drawSensorIcon(70, 50, true);

  update();
}

void OLEDDisplay::showDataScreen(SensorData* data) {
  // Use the new clock screen instead (default to 24-hour format)
  showClockScreen(data, true);
}

void OLEDDisplay::showDataScreen(SensorData* data, bool use24HourFormat) {
  // Use the new clock screen with specified time format
  showClockScreen(data, use24HourFormat);
}


void OLEDDisplay::showErrorScreen(String error) {
  if (!displayInitialized) return;

  clear();

  // Error title
  centerText("ERROR", 8, 2);

  // Error message (word wrap for long messages)
  display->setTextSize(1);
  int y = 28;
  int maxCharsPerLine = 21; // 128 pixels / 6 pixels per char

  for (int i = 0; i < error.length(); i += maxCharsPerLine) {
    String line = error.substring(i, min(i + maxCharsPerLine, (int)error.length()));
    centerText(line, y, 1);
    y += 10;
    if (y > 50) break; // Don't overflow display
  }

  update();
}

void OLEDDisplay::showMessage(String title, String message, int duration) {
  if (!displayInitialized) return;

  clear();

  centerText(title, 20, 2);
  centerText(message, 40, 1);

  update();

  if (duration > 0) {
    delay(duration);
  }
}

void OLEDDisplay::setBrightness(uint8_t brightness) {
  if (!displayInitialized) return;

  // SSD1306 doesn't have brightness control, but we can simulate it
  // by using contrast control (0-255)
  display->ssd1306_command(SSD1306_SETCONTRAST);
  display->ssd1306_command(brightness);
}

// ============================================================================
// NEW CLOCK-FOCUSED DISPLAY
// ============================================================================

// Simplified lunar calendar calculation (basic algorithm)
LunarDate OLEDDisplay::getLunarDate(int year, int month, int day) {
  LunarDate lunar;

  // This is a simplified lunar calendar calculation
  // Reference: October 19, 2025 (Gregorian) = August 28, 2025 (Lunar)
  // Using known reference point for better accuracy

  // Calculate days since reference date (Jan 1, 2025)
  int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
    daysInMonth[1] = 29; // Leap year
  }

  // Calculate day of year
  int dayOfYear = day;
  for (int i = 0; i < month - 1; i++) {
    dayOfYear += daysInMonth[i];
  }

  // Reference: Jan 1, 2025 = Lunar Dec 2, 2024 (approximately day 2 of month 12)
  // October 19, 2025 is day 292 of 2025
  // October 19, 2025 = Lunar August 28, 2025

  // For 2025, use lookup table for better accuracy
  // Reference: Oct 19, 2025 = Lunar 8/28
  // Working backwards: Oct 19 = day 292, lunar 8/28 means lunar 8/1 = day 292 - 27 = day 265
  if (year == 2025) {
    // Lunar month start dates (day of year in 2025)
    // Calculated based on Oct 19, 2025 = Lunar 8/28
    // Array index = lunar month number
    // Oct 19 = day 292, lunar 8/28 → lunar 8/1 = day 265
    int lunarMonthStarts[] = {
      0,    // Month 0 (placeholder)
      29,   // Month 1 starts Jan 29 (day 29)
      58,   // Month 2 starts Feb 27 (day 58)
      88,   // Month 3 starts Mar 29 (day 88)
      117,  // Month 4 starts Apr 27 (day 117)
      147,  // Month 5 starts May 27 (day 147)
      176,  // Month 6 starts Jun 25 (day 176)
      206,  // Month 7 starts Jul 25 (day 206)
      265,  // Month 8 starts Sep 22 (day 265) ← Oct 19 (day 292) = 8/28 ✓
      294,  // Month 9 starts Oct 21 (day 294)
      323,  // Month 10 starts Nov 19 (day 323)
      353,  // Month 11 starts Dec 19 (day 353)
      383   // Month 12 starts Jan 18, 2026 (day 383 of 2025)
    };

    lunar.year = 2025;
    lunar.isLeapMonth = false;

    // Find which lunar month we're in
    // Oct 19 = day 292, should find month 8 starting at day 265
    // 292 >= 265? Yes → month = 8, day = 292 - 265 + 1 = 28 ✓
    for (int i = 12; i >= 1; i--) {
      if (dayOfYear >= lunarMonthStarts[i]) {
        lunar.month = i;
        lunar.day = dayOfYear - lunarMonthStarts[i] + 1;
        break;
      }
    }
  } else {
    // For other years, use approximate calculation
    int daysSinceRef = (year - 2025) * 365 + (year - 2025) / 4 + dayOfYear - 292;

    int totalLunarDays = daysSinceRef + 28; // Oct 19, 2025 = Lunar 8/28
    if (totalLunarDays < 0) totalLunarDays += 365;

    int lunarDayOfYear = totalLunarDays % 354; // Lunar year ~354 days
    lunar.month = (lunarDayOfYear / 30) + 1;
    lunar.day = (lunarDayOfYear % 30) + 1;
    lunar.year = year;
    lunar.isLeapMonth = false;
  }

  return lunar;
}

String OLEDDisplay::getFooterText(SensorData* data) {
  if (!data) return "No data available   ";

  String footer = "";

  // PM2.5 and PM10 (compact format)
  if (data->valid) {
    footer += "PM2.5:" + String(data->pm2_5_atm) + " ";
    footer += "PM10:" + String(data->pm10_atm) + " ";
  } else {
    footer += "PM:-- ";
  }

  // CO2
  if (data->co2_valid) {
    footer += "CO2:" + String(data->co2_ppm) + "ppm ";
  } else {
    footer += "CO2:-- ";
  }

  // Temperature and Humidity (compact format)
  if (data->bme280_valid) {
    footer += "T:" + String(data->temperature, 1) + "C ";
    footer += "H:" + String(data->humidity, 0) + "% ";
    footer += "P:" + String(data->pressure, 0) + "hPa ";
  } else {
    footer += "T:-- H:-- ";
  }

  // Add spacing for smooth scrolling loop
  footer += "     ";

  return footer;
}

void OLEDDisplay::drawScrollingFooter(String text) {
  if (!displayInitialized) return;

  // Screen layout (128x64 pixels):
  // y=0-25:  Time (size 3, 24px height) + 2px padding
  // y=26-27: Spacing
  // y=28-35: Date (size 1, 8px height)
  // y=36-47: Spacing (increased to push footer down)
  // y=48:    Separator line
  // y=49-63: Footer area (15 pixels, use 8px for text)

  int separatorY = 48;      // Moved down from 38
  int footerTextY = 55;     // Moved down from 40

  // Draw separator line
  display->drawLine(0, separatorY, OLED_WIDTH, separatorY, SSD1306_WHITE);

  // Clear footer text area (one line = 8 pixels height)
  display->fillRect(0, footerTextY, OLED_WIDTH, 14, SSD1306_BLACK);

  // Calculate text width (6 pixels per character in size 1)
  int textWidth = text.length() * 6;

  // Scroll every 30ms, move 2 pixels at a time for faster scrolling
  if (millis() - lastFooterScroll > 30) {
    footerScrollPosition += 12;  // Move 2 pixels instead of 1
    // When text completely scrolls off screen, reset to start from right again
    if (footerScrollPosition > textWidth + OLED_WIDTH) {
      footerScrollPosition = 0;
    }
    lastFooterScroll = millis();
  }

  // CRITICAL: Disable text wrapping to prevent second line
  display->setTextWrap(false);

  // Draw scrolling text - starts from right edge, scrolls left, loops forever
  display->setTextSize(1);
  display->setCursor(OLED_WIDTH - footerScrollPosition, footerTextY);
  display->print(text);

  // Re-enable text wrapping for other screens
  display->setTextWrap(true);
}

void OLEDDisplay::showClockScreen(SensorData* data, bool use24HourFormat) {
  if (!displayInitialized) return;

  clear();

  // Get current time
  time_t now = time(nullptr);
  struct tm* timeinfo = localtime(&now);

  // ===== TIME (Biggest size) =====
  display->setTextSize(3);
  char timeStr[12];  // Increased size for "HH:MM AM"

  if (use24HourFormat) {
    // 24-hour format: HH:MM
    sprintf(timeStr, "%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min);
  } else {
    // 12-hour format: HH:MM AM/PM
    int hour12 = timeinfo->tm_hour % 12;
    if (hour12 == 0) hour12 = 12;  // Convert 0 to 12 for midnight/noon
    const char* ampm = (timeinfo->tm_hour < 12) ? "AM" : "PM";
    sprintf(timeStr, "%2d:%02d", hour12, timeinfo->tm_min);

    // Add AM/PM in smaller text below the time
    display->setTextSize(1);
    int ampmWidth = 2 * 6;  // 2 chars * 6 pixels
    int ampmX = (OLED_WIDTH - ampmWidth) / 2;
    display->setCursor(ampmX + 60, 8);  // Position to the right of time
    display->print(ampm);
    display->setTextSize(3);  // Reset to size 3 for time
  }

  // Center the time
  int timeWidth = strlen(timeStr) * 18; // 18 pixels per char at size 3
  int timeX = (OLED_WIDTH - timeWidth) / 2;
  display->setCursor(timeX, 2);
  display->print(timeStr);

  // ===== DATE (Gregorian + Lunar combined) =====
  display->setTextSize(1);

  // Get lunar date
  LunarDate lunar = getLunarDate(timeinfo->tm_year + 1900,
                                  timeinfo->tm_mon + 1,
                                  timeinfo->tm_mday);

  // Combine Gregorian and Lunar: "2025-10-19 (AL 10/15)"
  char dateStr[30];
  sprintf(dateStr, "%04d-%02d-%02d (AL %d/%d)",
          timeinfo->tm_year + 1900,
          timeinfo->tm_mon + 1,
          timeinfo->tm_mday,
          lunar.month,
          lunar.day);

  // Center the combined date
  int dateWidth = strlen(dateStr) * 6; // 6 pixels per char at size 1
  int dateX = (OLED_WIDTH - dateWidth) / 2;
  display->setCursor(dateX, 32);
  display->print(dateStr);

  // ===== SCROLLING FOOTER (now has more space) =====
  String footerText = getFooterText(data);
  drawScrollingFooter(footerText);

  update();
}
