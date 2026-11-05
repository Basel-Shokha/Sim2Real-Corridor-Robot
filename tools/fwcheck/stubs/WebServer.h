#pragma once
#include "WiFi.h"
#include <functional>
#define HTTP_GET 1
#define HTTP_POST 2
#define HTTP_ANY 3
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
struct WebServer { WebServer(int) {} void on(const char*, int, std::function<void()>) {} void on(const char*, std::function<void()>) {}
  void begin() {} void handleClient() {} void send(int, const char*, const String& = String()) {} void sendContent(const String&) {}
  void setContentLength(size_t) {} bool hasArg(const char*) { return false; } String arg(const char*) { return ""; }
  void sendHeader(const String&, const String&, bool = false) {} void onNotFound(std::function<void()>) {} };
