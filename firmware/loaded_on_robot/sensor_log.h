// sensor_log.h - the SENSORS profile's measurement log (LOAD SENSORS).
//
// One record per control tick (the tick runs when all three ToF have a fresh sample): the three readings and
// range statuses, how old each reading was when the controller consumed it, the actual loop period and the
// encoder speeds. While a PC is connected the records are streamed as "R," lines; otherwise they go into a
// ring buffer in flash (LittleFS, /senslog.bin), from which a summary is computed on reconnect (LOG SUMMARY)
// and the full log can be downloaded (LOG GET, or /senslog.csv on the web page).
//
// Times: "ready" = when the firmware's ~1 ms data-ready poll saw the sample (up to ~1 ms after the sensor
// finished), "consume" = when the control tick used it, age = consume - ready. The sample's exposure centre is a
// further half timing budget earlier, so the total delay of a reading = age + budget/2.
#pragma once
#include <Arduino.h>
#include <LittleFS.h>

struct __attribute__((packed)) SensRec {
    uint32_t t_us;        // consume time (esp_timer, us since boot; wraps after 71 min)
    uint32_t period_us;   // time since the previous control tick
    uint16_t mm[3];       // raw readings, sim order right / front / left
    uint16_t age_10us[3]; // consume - ready, in 10 us (max 655 ms)
    int16_t enc_mms[2];   // encoder speeds L / R, mm/s
    uint8_t st[3];        // VL53L1X range status (0 = valid)
    uint8_t fresh;        // bit k = sensor k had a new sample this tick
    uint8_t pad[2];
};
static_assert(sizeof(SensRec) == 30, "SensRec layout: 30 bytes per record");

class SensLog {
public:
    static const uint32_t CAPACITY = 20000;  // records: 600 KB, ~6.7 min at 50 Hz (default partition: 1.5 MB)
    static const uint32_t MAGIC = 0x31474C53;  // "SLG1"

    bool begin() {
        ok_ = LittleFS.begin(true);  // formats the partition on first use
        if (!ok_) return false;
        if (!LittleFS.exists(PATH)) return clear();
        File f = LittleFS.open(PATH, "r");
        uint32_t h[4] = {0, 0, 0, 0};
        if (!f || f.read((uint8_t*)h, sizeof h) != sizeof h || h[0] != MAGIC || h[1] != CAPACITY) { f.close(); return clear(); }
        head_ = h[2]; count_ = h[3];
        f.close();
        return true;
    }
    bool ok() const { return ok_; }
    uint32_t count() const { return count_; }

    bool clear() {
        if (!ok_) return false;
        LittleFS.remove(PATH);
        File f = LittleFS.open(PATH, "w");
        if (!f) return false;
        head_ = count_ = 0;
        writeHeader(f);
        f.close();
        return true;
    }
    // Appends n records (called from loop(), never from the control task: flash writes can take milliseconds).
    bool append(const SensRec* r, int n) {
        if (!ok_ || n <= 0) return false;
        File f = LittleFS.open(PATH, "r+");
        if (!f) return false;
        for (int i = 0; i < n; ++i) {
            f.seek(HDR + (head_ % CAPACITY) * sizeof(SensRec));
            f.write((const uint8_t*)&r[i], sizeof(SensRec));
            head_ = (head_ + 1) % CAPACITY;
            if (count_ < CAPACITY) ++count_;
        }
        writeHeader(f);
        f.close();
        return true;
    }
    // Record i in time order (0 = oldest). Use with an open file for speed.
    File openRead() { return LittleFS.open(PATH, "r"); }
    bool read(File& f, uint32_t i, SensRec& r) const {
        uint32_t oldest = (head_ + CAPACITY - count_) % CAPACITY;
        if (!f.seek(HDR + ((oldest + i) % CAPACITY) * sizeof(SensRec))) return false;
        return f.read((uint8_t*)&r, sizeof r) == sizeof r;
    }

    // Summary of everything in the log, printed to `out`. budget_ms: ToF timing budget (for the total delay).
    void summary(Print& out, float budget_ms) {
        if (!ok_ || count_ == 0) { out.println("SENS SUMMARY: log empty (it records while no PC is connected)"); return; }
        // Histograms in 0.1 ms bins: ages up to 100 ms, periods up to 200 ms.
        // heap, allocated on first use (static DRAM is full once BLE is linked in)
        static uint16_t* age_h = (uint16_t*)malloc(1000 * sizeof(uint16_t));
        static uint16_t* per_h = (uint16_t*)malloc(2000 * sizeof(uint16_t));
        if (!age_h || !per_h) { out.println("SENS SUMMARY: out of memory"); return; }
        memset(age_h, 0, 1000 * sizeof(uint16_t)); memset(per_h, 0, 2000 * sizeof(uint16_t));
        double sum[3] = {0, 0, 0}, sq[3] = {0, 0, 0}, age_sum = 0, per_sum = 0;
        uint32_t n_ok[3] = {0, 0, 0}, n_fresh[3] = {0, 0, 0}, drop[3] = {0, 0, 0}, n_age = 0, n_per = 0;
        uint16_t mn[3] = {65535, 65535, 65535}, mx[3] = {0, 0, 0};
        float age_max = 0, per_max = 0;
        uint32_t t_first = 0, t_last = 0;
        File f = openRead();
        SensRec r;
        for (uint32_t i = 0; i < count_; ++i) {
            if (!read(f, i, r)) break;
            if (i == 0) t_first = r.t_us;
            t_last = r.t_us;
            if (i > 0) {  // the first record's period spans the gap before logging started
                float p = r.period_us / 1000.0f;
                per_sum += p; ++n_per; if (p > per_max) per_max = p;
                per_h[p >= 199.9f ? 1999 : (int)(p * 10)]++;
            }
            for (int k = 0; k < 3; ++k) {
                if (!(r.fresh & (1 << k))) continue;
                ++n_fresh[k];
                float a = r.age_10us[k] / 100.0f;
                age_sum += a; ++n_age; if (a > age_max) age_max = a;
                age_h[a >= 99.9f ? 999 : (int)(a * 10)]++;
                if (r.st[k] != 0) { ++drop[k]; continue; }
                sum[k] += r.mm[k]; sq[k] += (double)r.mm[k] * r.mm[k]; ++n_ok[k];
                if (r.mm[k] < mn[k]) mn[k] = r.mm[k];
                if (r.mm[k] > mx[k]) mx[k] = r.mm[k];
            }
        }
        f.close();
        float span_s = (uint32_t)(t_last - t_first) / 1e6f;
        // Percentile from a 0.1 ms histogram (bin centre), never above the observed maximum.
        auto pct = [](uint16_t* h, int bins, uint32_t n, float q, float max_seen) {
            uint32_t target = (uint32_t)(q * n), acc = 0;
            for (int b = 0; b < bins; ++b) { acc += h[b]; if (acc > target) return fminf(b / 10.0f + 0.05f, max_seen); }
            return max_seen;
        };
        static const char* NAME[3] = {"right", "front", "left"};
        out.printf("SENS SUMMARY: %lu records over %.1f s (ring of %lu)\n", (unsigned long)count_, span_s, (unsigned long)CAPACITY);
        for (int k = 0; k < 3; ++k) {
            double m = n_ok[k] ? sum[k] / n_ok[k] : 0;
            double sd = n_ok[k] > 1 ? sqrt(fmax(0.0, (sq[k] - n_ok[k] * m * m) / (n_ok[k] - 1))) : 0;
            out.printf("SENS %-5s: n %lu, mean %.1f mm, std %.2f mm, min %u, max %u, dropouts %lu (%.1f %%), rate %.1f Hz\n",
                       NAME[k], (unsigned long)n_ok[k], m, sd, n_ok[k] ? mn[k] : 0, mx[k], (unsigned long)drop[k],
                       n_fresh[k] ? 100.0 * drop[k] / n_fresh[k] : 0.0, span_s > 0 ? n_fresh[k] / span_s : 0.0f);
        }
        float age_mean = n_age ? age_sum / n_age : 0, per_mean = n_per ? per_sum / n_per : 0;
        float a5 = pct(age_h, 1000, n_age, 0.05f, age_max), a95 = pct(age_h, 1000, n_age, 0.95f, age_max);
        out.printf("SENS age (consume - data-ready seen): mean %.2f ms, p5 %.2f, p95 %.2f, max %.2f ms\n", age_mean, a5, a95, age_max);
        out.printf("SENS loop period: mean %.2f ms, p95 %.2f, max %.2f ms (= %.1f Hz)\n", per_mean,
                   pct(per_h, 2000, n_per, 0.95f, per_max), per_max, per_mean > 0 ? 1000.0f / per_mean : 0.0f);
        float total = age_mean + budget_ms / 2;
        out.printf("SENS total reading delay = age %.2f + budget/2 %.1f = %.2f ms (mean)\n", age_mean, budget_ms / 2, total);
        // The sim draws the age per reading as tof_latency_s + uniform(0, tof_latency_jitter_s).
        out.printf("SENS for the sim (error_params.txt): tof_latency_s %.4f   tof_latency_jitter_s %.4f\n",
                   (a5 + budget_ms / 2) / 1000.0f, fmaxf(0.0f, a95 - a5) / 1000.0f);
    }

private:
    static constexpr const char* PATH = "/senslog.bin";
    static const uint32_t HDR = 16;
    bool ok_ = false;
    uint32_t head_ = 0, count_ = 0;
    void writeHeader(File& f) {
        uint32_t h[4] = {MAGIC, CAPACITY, head_, count_};
        f.seek(0);
        f.write((const uint8_t*)h, sizeof h);
    }
};

// CSV row of one record (shared by the live stream, LOG GET and the web download).
static const char* SENS_HEADER =
    "t_ms,tof_r_mm,tof_f_mm,tof_l_mm,st_r,st_f,st_l,fresh,ready_r_us,ready_f_us,ready_l_us,consume_us,"
    "age_r_ms,age_f_ms,age_l_ms,period_ms,enc_l_mms,enc_r_mms";
static inline int SensRow(char* b, size_t n, const SensRec& r) {
    uint32_t ready[3];
    for (int k = 0; k < 3; ++k) ready[k] = r.t_us - r.age_10us[k] * 10u;
    return snprintf(b, n, "%.3f,%u,%u,%u,%u,%u,%u,%u,%lu,%lu,%lu,%lu,%.2f,%.2f,%.2f,%.3f,%d,%d", r.t_us / 1000.0, r.mm[0], r.mm[1],
                    r.mm[2], r.st[0], r.st[1], r.st[2], r.fresh, (unsigned long)ready[0], (unsigned long)ready[1],
                    (unsigned long)ready[2], (unsigned long)r.t_us, r.age_10us[0] / 100.0, r.age_10us[1] / 100.0,
                    r.age_10us[2] / 100.0, r.period_us / 1000.0, r.enc_mms[0], r.enc_mms[1]);
}
