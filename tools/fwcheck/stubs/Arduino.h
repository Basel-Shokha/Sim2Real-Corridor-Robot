#pragma once
// PC stand-in for the Arduino / ESP32 API: just enough to type-check robot_fw.ino (not to run it).
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <string>
#include <cstdarg>
using std::isfinite;
typedef uint8_t byte;
struct String : std::string {
  String() {} String(const char* s) : std::string(s ? s : "") {} String(const std::string& s) : std::string(s) {}
  template <class T, class = typename std::enable_if<std::is_arithmetic<T>::value>::type> String(T v, int d = 2) : std::string(std::to_string(v)) {}
  void toUpperCase() {} void toLowerCase() {} void trim() {} int toInt() const { return 0; } float toFloat() const { return 0; }
  bool equalsIgnoreCase(const String&) const { return false; } bool startsWith(const String&) const { return false; }
  String substring(size_t a, size_t b = npos) const { return String(substr(a, b - a)); } int indexOf(char, int = 0) const { return -1; }
  int indexOf(const char*, int = 0) const { return -1; } const char* c_str() const { return std::string::c_str(); }
  void concat(const char* s, size_t n) { append(s, n); } void replace(const char*, const char*) {}
  char operator[](size_t i) const { return std::string::operator[](i); } char& operator[](size_t i) { return std::string::operator[](i); }
  void remove(int, int = 1) {} unsigned length() const { return (unsigned)size(); }
};
inline String operator+(const String& a, const char* b) { return String(std::string(a) + b); }
inline String operator+(const char* a, const String& b) { return String(a + std::string(b)); }
inline String operator+(const String& a, const String& b) { return String(std::string(a) + std::string(b)); }
struct Print { virtual size_t write(uint8_t) { return 1; } virtual size_t write(const uint8_t* b, size_t n) { return n; }
  size_t printf(const char*, ...) { return 0; } template <class T> size_t print(T) { return 0; } template <class T> size_t println(T) { return 0; }
  size_t println() { return 0; } template <class T> size_t print(T, int) { return 0; } virtual ~Print() {} };
struct Stream : Print { int available() { return 0; } int read() { return -1; } int availableForWrite() { return 100; } };
struct HardwareSerial : Stream { void setTxBufferSize(int) {} void begin(long) {} void setTimeout(int) {} operator bool() { return true; } };
extern HardwareSerial Serial;
struct IPAddress { String toString() const { return ""; } };
inline unsigned long millis() { return 0; } inline unsigned long micros() { return 0; } inline void delay(unsigned long) {}
inline void pinMode(int, int) {} inline void digitalWrite(int, int) {} inline int analogRead(int) { return 0; }
inline void analogWrite(int, int) {} inline int digitalRead(int) { return 0; } inline void analogReadResolution(int) {}
inline void analogSetAttenuation(int) {}
#define OUTPUT 1
#define INPUT 0
#define INPUT_PULLUP 2
#define HIGH 1
#define LOW 0
#define ADC_11db 3
template <class T> T constrain(T v, T a, T b) { return v < a ? a : v > b ? b : v; }
struct EspClass { void restart() {} uint32_t getFreeHeap() { return 0; } };
extern EspClass ESP;

// Same math macros as the real esp32 core (Arduino.h): a variable named like one of these breaks the real build.
#define PI         3.1415926535897932384626433832795
#define HALF_PI    1.5707963267948966192313216916398
#define TWO_PI     6.283185307179586476925286766559
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define EULER      2.718281828459045235360287471352
