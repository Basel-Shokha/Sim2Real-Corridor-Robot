#pragma once
#include <cstdint>
struct VL53L1X { enum DistanceMode { Short, Medium, Long }; enum RangeStatus { RangeValid = 0 };
  struct { RangeStatus range_status; uint16_t range_mm; } ranging_data;
  bool init() { return true; } void setAddress(uint8_t) {} bool setDistanceMode(DistanceMode) { return true; } bool setMeasurementTimingBudget(uint32_t) { return true; }
  void startContinuous(uint32_t) {} void stopContinuous() {} bool dataReady() { return false; } uint16_t read(bool = true) { return 0; } void setTimeout(int) {} bool timeoutOccurred() { return false; }
  void setBus(void*) {} static const char* rangeStatusToString(RangeStatus) { return ""; } void setROISize(int, int) {} };
