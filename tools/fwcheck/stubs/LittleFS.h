#pragma once
#include "Arduino.h"
struct File : Stream { operator bool() const { return true; } bool seek(uint32_t) { return true; } size_t read(uint8_t*, size_t n) { return n; }
  size_t write(const uint8_t*, size_t n) override { return n; } void close() {} size_t size() { return 0; } void flush() {} };
struct LittleFSFS { bool begin(bool = false) { return true; } bool exists(const char*) { return true; } File open(const char*, const char*) { return {}; }
  bool remove(const char*) { return true; } bool mkdir(const char*) { return true; } size_t totalBytes() { return 0; } size_t usedBytes() { return 0; } };
extern LittleFSFS LittleFS;
