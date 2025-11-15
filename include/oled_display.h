#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <time.h>
#include "config.h"

// Forward declaration
struct SensorData;

// Display states for different screens
enum DisplayState {
  DISPLAY_BOOT,
  DISPLAY_WIFI_CONNECTING,
  DISPLAY_SENSOR_INIT,
  DISPLAY_READY,
  DISPLAY_DATA,
  DISPLAY_ERROR
};

// Lunar calendar structure
struct LunarDate {
  int year;
  int month;
  int day;
  bool isLeapMonth;
};

// OLED Display Class
class OLEDDisplay {
private:
  Adafruit_SSD1306* display;
  DisplayState currentState;
  unsigned long lastUpdate;
  unsigned long lastAnimation;
  unsigned long lastFooterScroll;
  int animationFrame;
  int footerScrollPosition;
  bool displayInitialized;

  // Animation and UI helpers
  void drawWiFiIcon(int x, int y, int strength);
  void drawSensorIcon(int x, int y, bool active);
  void centerText(String text, int y, int textSize = 1);
  void drawScrollingDots(int x, int y, int count);

  // Lunar calendar helper
  LunarDate getLunarDate(int year, int month, int day);

  // Footer scrolling
  String getFooterText(SensorData* data);
  void drawScrollingFooter(String text);
  
public:
  OLEDDisplay();
  ~OLEDDisplay();

  // Initialization
  bool begin();
  void clear();
  void update();

  // State management
  void setState(DisplayState state);
  DisplayState getState() { return currentState; }

  // Boot sequence screens
  void showBootScreen();
  void showWiFiConnecting(String ssid, int attempts);
  void showWiFiConnected(String ssid, String ip);
  void showSensorInit(String sensor, bool success);
  void showReady();

  // Main clock display screen
  void showClockScreen(SensorData* data, bool use24HourFormat = true);

  // Legacy screens (kept for compatibility)
  void showDataScreen(SensorData* data);
  void showDataScreen(SensorData* data, bool use24HourFormat);
  void showErrorScreen(String error);

  // Utility functions
  void showMessage(String title, String message, int duration = 2000);
  void setBrightness(uint8_t brightness);
  bool isInitialized() { return displayInitialized; }
};

// Global OLED instance declaration
extern OLEDDisplay oledDisplay;

#endif // OLED_DISPLAY_H
