#pragma once
#include "Arduino.h"
#define WIFI_OFF 0
#define WIFI_AP 1
#define WIFI_STA 2
#define WIFI_AP_STA 3
#define WL_CONNECTED 3
typedef int WiFiEvent_t;
struct WiFiEventInfo_t { struct { uint8_t reason; } wifi_sta_disconnected; };
#define ARDUINO_EVENT_WIFI_STA_DISCONNECTED 5
struct WiFiClient : Stream { using Stream::read; int read(uint8_t*, size_t) { return 0; } bool connected() { return false; } void stop() {} void setNoDelay(bool) {} int fd() { return 0; }
  operator bool() { return false; } size_t write(const uint8_t*, size_t n) override { return n; } };
struct WiFiServer { WiFiServer(int) {} void begin() {} bool hasClient() { return false; } WiFiClient accept() { return {}; } void setNoDelay(bool) {} };
struct WiFiClass { void mode(int) {} bool softAP(const char*, const char* = 0) { return true; } IPAddress softAPIP() { return {}; }
  IPAddress localIP() { return {}; } int status() { return 0; } void begin(const char*, const char*) {} void setSleep(bool) {}
  String macAddress() { return ""; } void macAddress(uint8_t*) {} void disconnect(bool = 0) {}
  void persistent(bool) {} void setAutoReconnect(bool) {} String SSID() { return ""; } String SSID(int) { return ""; } int RSSI(int) { return 0; } int channel(int) { return 0; }
  int scanNetworks() { return 0; } void scanDelete() {} void onEvent(void (*)(WiFiEvent_t, WiFiEventInfo_t), int) {} int getMode() { return 0; } };
extern WiFiClass WiFi;
