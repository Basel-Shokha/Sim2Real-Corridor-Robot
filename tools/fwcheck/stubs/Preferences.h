#pragma once
#include "Arduino.h"
struct Preferences { bool begin(const char*, bool) { return true; } void end() {} bool clear() { return true; } bool isKey(const char*) { return false; }
  int getInt(const char*, int d = 0) { return d; } void putInt(const char*, int) {} unsigned getUInt(const char*, unsigned d = 0) { return d; }
  void putUInt(const char*, unsigned) {} float getFloat(const char*, float d = 0) { return d; } void putFloat(const char*, float) {}
  String getString(const char*, const String& d = String()) { return d; } void putString(const char*, const String&) {}
  size_t getBytesLength(const char*) { return 0; } size_t getBytes(const char*, void*, size_t) { return 0; } void putBytes(const char*, const void*, size_t) {}
  bool remove(const char*) { return true; } };
