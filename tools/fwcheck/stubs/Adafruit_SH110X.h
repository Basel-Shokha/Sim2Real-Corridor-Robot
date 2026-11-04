#pragma once
#include "Wire.h"
#define SH110X_WHITE 1
struct Adafruit_SH1106G : Print { Adafruit_SH1106G(int, int, TwoWire*, int = -1) {} bool begin(int = 0, bool = true) { return true; }
  void clearDisplay() {} void setTextSize(int) {} void setTextColor(int) {} void setCursor(int, int) {} void display() {} void setRotation(int) {} };
