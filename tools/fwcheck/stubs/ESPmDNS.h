#pragma once
#include "Arduino.h"
struct MDNSResponder { bool begin(const char*) { return true; } void addService(const char*, const char*, int) {} };
extern MDNSResponder MDNS;
