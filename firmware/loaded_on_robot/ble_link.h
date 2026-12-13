// ble_link.h - Bluetooth Low Energy link: the same text line protocol as USB serial and TCP, over the Nordic UART
// Service with the SAME UUIDs as Robot Tuner's generated sketch (Basel-Shokha/Robot-Tuner robot_tuner_min.ino, and its
// web/js/serial.js connectBle): service 6E400001-..., RX (PC -> robot, write / write without response) 6E400002-...,
// TX (robot -> PC, notify) 6E400003-.... A page connects with Web Bluetooth (Chrome / Edge), no pairing, no COM port.
//
// Timing (why this cannot slow the control tick):
//  * received bytes are copied into a ring buffer by the BLE stack's callback; loop() reads whole lines from it and
//    runs them through handleCommand(), like the serial and TCP lines;
//  * output goes into a second ring buffer (loop() only); a low-priority task on core 0 (where WiFi / BT run, not
//    the control and wheel tasks on core 1) sends it as notifications of up to MTU - 3 bytes, paced a few ms apart.
//    Telemetry is dropped first when the buffer is full (counted, BLE in STATUS), like the TCP link.
//  * the robot asks for a 7.5-15 ms connection interval right after a PC connects (what makes it fast).
// Flash: Bluedroid BLE + WiFi + the web server do not fit the default 1.25 MB app partition. Build with
// Tools > Partition Scheme > "No OTA (2MB APP/2MB SPIFFS)" (NVS stays where it is: saved parameters survive; the
// LittleFS logs are re-formatted once), or set USE_BLE 0 below to build without Bluetooth.
#pragma once
#ifndef USE_BLE
#define USE_BLE 0  // OFF for now: WiFi + USB only (set 1 for Bluetooth; needs the "No OTA (2MB APP/2MB SPIFFS)" partition scheme)
#endif

#if USE_BLE
#include <esp_mac.h>
#include <esp_heap_caps.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2902.h>

#define BLE_NAME_PREFIX "STR-Robot"  // + "-XXXX" (end of the MAC), like the WiFi access point
static const char* BLE_NUS_SVC = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* BLE_NUS_RX = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* BLE_NUS_TX = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

class BleLink : public BLEServerCallbacks, public BLECharacteristicCallbacks {
 public:
    volatile bool conn = false;
    volatile uint16_t mtu = 23;                 // ATT MTU of the connection (23 until the PC asks for more)
    uint32_t tx_bytes = 0, tx_notes = 0, tx_dropped = 0, rx_bytes = 0, connects = 0;
    char name[24] = BLE_NAME_PREFIX;

    bool begin() {
        uint8_t mac[6]; esp_read_mac(mac, ESP_MAC_BT);
        snprintf(name, sizeof name, "%s-%02X%02X", BLE_NAME_PREFIX, mac[4], mac[5]);
        BLEDevice::init(name);
        BLEDevice::setMTU(247);                 // the largest the ESP32 offers; the PC chooses the smaller of the two
        srv_ = BLEDevice::createServer();
        srv_->setCallbacks(this);
        BLEService* svc = srv_->createService(BLE_NUS_SVC);
        tx_ = svc->createCharacteristic(BLE_NUS_TX, BLECharacteristic::PROPERTY_NOTIFY);
        tx_->addDescriptor(new BLE2902());
        BLECharacteristic* rx = svc->createCharacteristic(BLE_NUS_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
        rx->setCallbacks(this);
        svc->start();
        BLEAdvertising* adv = BLEDevice::getAdvertising();
        adv->addServiceUUID(BLE_NUS_SVC);
        adv->setScanResponse(true);
        BLEDevice::startAdvertising();
        xTaskCreatePinnedToCore(txTask, "bletx", 4096, this, 1, nullptr, 0);
        return true;
    }
    bool connected() const { return conn; }

    // ---- BLE stack callbacks (BLE task) ----
    void onConnect(BLEServer* s, esp_ble_gatts_cb_param_t* param) override {
        conn = true; mtu = 23; ++connects;
        // 7.5 .. 15 ms connection interval (units of 1.25 ms), no slave latency, 4 s supervision timeout.
        s->updateConnParams(param->connect.remote_bda, 6, 12, 0, 400);
    }
    void onDisconnect(BLEServer* s) override {
        conn = false; mtu = 23;
        portENTER_CRITICAL(&mux_); th_ = tt_ = 0; portEXIT_CRITICAL(&mux_);
        s->startAdvertising();
    }
    void onMtuChanged(BLEServer*, esp_ble_gatts_cb_param_t* param) override { mtu = param->mtu.mtu; }
    void onWrite(BLECharacteristic* c) override {
        auto v = c->getValue();
        for (size_t i = 0; i < v.length(); ++i) {
            uint16_t nx = (uint16_t)((rh_ + 1) % sizeof rb_);
            if (nx != rt_) { rb_[rh_] = (uint8_t)v[i]; rh_ = nx; }
        }
        rx_bytes += v.length();
    }

    // ---- loop() side ----
    int read() { if (rh_ == rt_) return -1; uint8_t c = rb_[rt_]; rt_ = (uint16_t)((rt_ + 1) % sizeof rb_); return c; }
    size_t room() const { size_t used = (th_ + sizeof tb_ - tt_) % sizeof tb_; return sizeof tb_ - 1 - used; }
    // Queues bytes for sending. Telemetry is dropped when it would leave less than a quarter of the buffer free;
    // other output (command answers, messages) waits up to 1.5 s for room (it is never needed during a run's
    // control loop: loop() only, and only while a PC is connected over Bluetooth).
    void queue(const char* s, size_t n, bool is_telemetry) {
        if (!conn) return;
        if (is_telemetry) { if (n + sizeof tb_ / 4 > room()) { ++tx_dropped; return; } }
        else {
            uint32_t t0 = millis();
            while (n > room() && conn && millis() - t0 < 1500) {
                if (room() > 64) { size_t k = room() - 64; put(s, k); s += k; n -= k; }
                vTaskDelay(pdMS_TO_TICKS(2));
            }
            if (n > room()) { ++tx_dropped; return; }
        }
        put(s, n);
    }
    void queueLine(const char* s, bool is_telemetry) {
        char line[400];
        size_t n = strnlen(s, sizeof line - 2);
        memcpy(line, s, n); line[n++] = '\n';
        queue(line, n, is_telemetry);
    }

 private:
    BLEServer* srv_ = nullptr;
    BLECharacteristic* tx_ = nullptr;
    uint8_t rb_[1536]; volatile uint16_t rh_ = 0, rt_ = 0;          // PC -> robot
    uint8_t tb_[8192]; volatile uint16_t th_ = 0, tt_ = 0;          // robot -> PC
    portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;

    void put(const char* s, size_t n) {
        portENTER_CRITICAL(&mux_);
        for (size_t i = 0; i < n; ++i) { tb_[th_] = (uint8_t)s[i]; th_ = (uint16_t)((th_ + 1) % sizeof tb_); }
        portEXIT_CRITICAL(&mux_);
    }
    static void txTask(void* arg) {
        BleLink* b = (BleLink*)arg;
        uint8_t chunk[244];
        for (;;) {
            if (!b->conn || b->th_ == b->tt_) { vTaskDelay(pdMS_TO_TICKS(2)); continue; }
            size_t maxn = b->mtu > 3 ? (size_t)b->mtu - 3 : 20;
            if (maxn > sizeof chunk) maxn = sizeof chunk;
            size_t n = 0;
            portENTER_CRITICAL(&b->mux_);
            while (n < maxn && b->tt_ != b->th_) { chunk[n++] = b->tb_[b->tt_]; b->tt_ = (uint16_t)((b->tt_ + 1) % sizeof b->tb_); }
            portEXIT_CRITICAL(&b->mux_);
            if (n == 0) continue;
            b->tx_->setValue(chunk, n);
            b->tx_->notify();
            b->tx_bytes += n; ++b->tx_notes;
            vTaskDelay(pdMS_TO_TICKS(3));  // as Robot Tuner: let the stack send it (no congestion / lost packets)
        }
    }
};
static BleLink g_ble;

// Print target for command answers on the BLE link.
struct BleOut : public Print {
    size_t write(uint8_t c) override { char ch = (char)c; g_ble.queue(&ch, 1, false); return 1; }
    size_t write(const uint8_t* b, size_t n) override { g_ble.queue((const char*)b, n, false); return n; }
};
static BleOut g_bleOut;
#endif  // USE_BLE
