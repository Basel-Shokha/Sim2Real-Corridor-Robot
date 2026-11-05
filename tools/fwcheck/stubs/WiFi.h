#pragma once
#include "Arduino.h"
#define WIFI_AP 1
#define WIFI_STA 2
#define WIFI_AP_STA 3
#define WL_CONNECTED 3
struct WiFiClient : Stream { bool connected() { return false; } void stop() {} void setNoDelay(bool) {} int fd() { return 0; }
  operator bool() { return false; } size_t write(const uint8_t*, size_t n) override { return n; } };
struct WiFiServer { WiFiServer(int) {} void begin() {} bool hasClient() { return false; } WiFiClient accept() { return {}; } void setNoDelay(bool) {} };
struct WiFiClass { void mode(int) {} bool softAP(const char*, const char* = 0) { return true; } IPAddress softAPIP() { return {}; }
  IPAddress localIP() { return {}; } int status() { return 0; } void begin(const char*, const char*) {} void setSleep(bool) {}
  String macAddress() { return ""; } void macAddress(uint8_t*) {} void disconnect(bool = 0) {}
  void persistent(bool) {} void setAutoReconnect(bool) {} String SSID() { return ""; } int getMode() { return 0; } };
extern WiFiClass WiFi;
