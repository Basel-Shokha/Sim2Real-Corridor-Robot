// fwcheck stub: the esp32 core 3.x Bluedroid BLE API, only what ble_link.h uses (same signatures).
#pragma once
#include "Arduino.h"
typedef uint8_t esp_bd_addr_t[6];
union esp_ble_gatts_cb_param_t { struct { uint16_t conn_id; esp_bd_addr_t remote_bda; } connect; struct { uint16_t conn_id; uint16_t mtu; } mtu; };
class BLEServer;
class BLECharacteristic;
class BLEDescriptor { public: virtual ~BLEDescriptor() {} };
class BLEServerCallbacks { public: virtual ~BLEServerCallbacks() {}
    virtual void onConnect(BLEServer*) {} virtual void onConnect(BLEServer*, esp_ble_gatts_cb_param_t*) {}
    virtual void onDisconnect(BLEServer*) {} virtual void onMtuChanged(BLEServer*, esp_ble_gatts_cb_param_t*) {} };
class BLECharacteristicCallbacks { public: virtual ~BLECharacteristicCallbacks() {} virtual void onWrite(BLECharacteristic*) {} };
class BLECharacteristic { public:
    static const uint32_t PROPERTY_READ = 1, PROPERTY_WRITE = 2, PROPERTY_NOTIFY = 4, PROPERTY_WRITE_NR = 8;
    void addDescriptor(BLEDescriptor*) {} void setCallbacks(BLECharacteristicCallbacks*) {}
    String getValue() { return String(); } void setValue(uint8_t*, size_t) {} void notify(bool = true) {} };
class BLEService { public: BLECharacteristic* createCharacteristic(const char*, uint32_t) { return new BLECharacteristic(); } void start() {} };
class BLEServer { public: void setCallbacks(BLEServerCallbacks*) {} BLEService* createService(const char*) { return new BLEService(); }
    void startAdvertising() {} void updateConnParams(esp_bd_addr_t, uint16_t, uint16_t, uint16_t, uint16_t) {} };
class BLEAdvertising { public: void addServiceUUID(const char*) {} void setScanResponse(bool) {} };
class BLEDevice { public: static void init(String) {} static BLEServer* createServer() { return new BLEServer(); }
    static void setMTU(uint16_t) {} static BLEAdvertising* getAdvertising() { static BLEAdvertising a; return &a; } static void startAdvertising() {} };
