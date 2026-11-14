// run_log.h - FINAL profile: every control tick of a run, in flash (LittleFS ring buffer /runlog.bin).
//
// Telemetry over WiFi drops lines when the link stalls. This log does not depend on the link: while a run is
// active (START .. STOP) every control tick is written, whether a PC is connected or not. LOG GET (in the FINAL
// profile) or http://<robot>/runlog.csv downloads it; tools/robot_link.py saves it as runlog_<time>.csv.
//
// A record holds exactly what fw::RobotLogic::Step consumed (ToF in metres after bias / clamping, encoder speeds,
// dt) as float32, so tools/analyze_run.py can replay it through the PC controllers and check the firmware made the
// same decision bit for bit. It also holds what came out (wheel targets), what the wheels did (measured speed, PWM)
// and the controller's internal terms (c0..c3, same meaning as telemetry c0..c3).
#pragma once
#include <Arduino.h>
#include <LittleFS.h>

struct __attribute__((packed)) RunRec {
    uint32_t t_us;        // control tick time (esp_timer, us since boot)
    uint16_t run;         // run number (increments at every START, kept in NVS)
    uint8_t mode;         // fw::Mode
    uint8_t state;        // fw::RState (0 navigating, 1 emergency stop, 2 emergency reverse)
    float in_m[3];        // ToF input of RobotLogic::Step, metres (right, front, left)
    float enc[2];         // encoder speeds input, m/s (left, right)
    float dt;             // dt input, s
    float cmd[2];         // RobotLogic output v_l, v_r (m/s, before speed_scale)
    float c[4];           // controller terms (PID: err, integral, D, turn; LF: axis, walls, centre err, brake; NN: in0..3)
    int16_t pwm[2];       // applied PWM (forward positive)
    uint16_t mm[3];       // raw readings, mm
    uint8_t st[3];        // range status
    uint8_t fresh;        // bit mask of sensors with a new sample
    uint16_t age_10us[3]; // reading age at consume time (data-ready seen -> tick), 10 us units
    float speed_scale;    // targets sent to the wheels = cmd * speed_scale
    float odo[3];         // odometry x, y, theta
    float raw[2];         // the controller's own output (m/s) before output smoothing and NoReverse
};
static_assert(sizeof(RunRec) == 100, "RunRec layout: 100 bytes per record");

// Generic ring buffer of fixed-size records in one LittleFS file (header: magic, capacity, head, count).
template <typename R, uint32_t CAP, uint32_t MAGIC_>
class RingLog {
public:
    static const uint32_t CAPACITY = CAP;
    explicit RingLog(const char* path) : path_(path) {}
    bool begin() {
        ok_ = LittleFS.begin(true);
        if (!ok_) return false;
        if (!LittleFS.exists(path_)) return clear();
        File f = LittleFS.open(path_, "r");
        uint32_t h[4] = {0, 0, 0, 0};
        if (!f || f.read((uint8_t*)h, sizeof h) != sizeof h || h[0] != MAGIC_ || h[1] != CAP) { f.close(); return clear(); }
        head_ = h[2]; count_ = h[3];
        f.close();
        return true;
    }
    bool ok() const { return ok_; }
    uint32_t count() const { return count_; }
    bool clear() {
        if (!ok_) return false;
        LittleFS.remove(path_);
        File f = LittleFS.open(path_, "w");
        if (!f) return false;
        head_ = count_ = 0;
        writeHeader(f);
        f.close();
        return true;
    }
    bool append(const R* r, int n) {  // from loop() only (flash writes take milliseconds)
        if (!ok_ || n <= 0) return false;
        File f = LittleFS.open(path_, "r+");
        if (!f) return false;
        for (int i = 0; i < n; ++i) {
            f.seek(HDR + (head_ % CAP) * sizeof(R));
            f.write((const uint8_t*)&r[i], sizeof(R));
            head_ = (head_ + 1) % CAP;
            if (count_ < CAP) ++count_;
        }
        writeHeader(f);
        f.close();
        return true;
    }
    File openRead() { return LittleFS.open(path_, "r"); }
    bool read(File& f, uint32_t i, R& r) const {  // i = 0 is the oldest record
        uint32_t oldest = (head_ + CAP - count_) % CAP;
        if (!f.seek(HDR + ((oldest + i) % CAP) * sizeof(R))) return false;
        return f.read((uint8_t*)&r, sizeof r) == sizeof r;
    }

private:
    static const uint32_t HDR = 16;
    const char* path_;
    bool ok_ = false;
    uint32_t head_ = 0, count_ = 0;
    void writeHeader(File& f) {
        uint32_t h[4] = {MAGIC_, CAP, head_, count_};
        f.seek(0);
        f.write((const uint8_t*)h, sizeof h);
    }
};

// The run log: ONE APPEND-ONLY FILE PER RUN (log segment), /r/<run>.bin, kept open while the run lasts.
//
// It used to be one 700 KB ring-buffer file, rewritten in place (seek + write + a header at offset 0, every 16
// records). LittleFS cannot overwrite inside a file: it copies everything from the changed spot to the end of the
// file, so each flush rewrote up to the whole 700 KB, about once a second. Flash writes stall BOTH CPU cores, so
// during every run the ToF were read late (~70 ms instead of 36 ms per sample), the web page froze (MANUAL link
// timeout after 1007 ms) and so on. Appending at the end of a file only writes the new bytes (plus one 4 KB block
// erase every ~40 records). The oldest run files are deleted when the total passes LIMIT_BYTES.
class RunFiles {
public:
    static const uint32_t LIMIT_BYTES = 640u * 1024u;
    static const uint32_t CAPACITY = LIMIT_BYTES / sizeof(RunRec);
    struct Iter { int idx = 0; long only = -1; File f; };

    bool begin(uint16_t newest_run) {
        ok_ = LittleFS.begin(true);
        if (!ok_) return false;
        LittleFS.mkdir("/r");
        if (LittleFS.exists("/runlog.bin")) LittleFS.remove("/runlog.bin");  // the old ring-buffer file
        n_ = 0; bytes_ = 0;
        for (int k = 400; k >= 0; --k) {  // run numbers only grow: look back from the newest one
            long id = (long)newest_run - k;
            if (id < 0 || !LittleFS.exists(path(id).c_str())) continue;
            File f = LittleFS.open(path(id).c_str(), "r");
            uint32_t sz = f ? (uint32_t)f.size() : 0;
            if (f) f.close();
            if (n_ == MAXF) dropOldest();
            ids_[n_] = id; sizes_[n_] = sz; ++n_; bytes_ += sz;
        }
        while (bytes_ > LIMIT_BYTES && n_ > 1) dropOldest();
        return true;
    }
    bool ok() const { return ok_; }
    uint32_t count() const { return bytes_ / sizeof(RunRec); }
    long newestRun() const { return n_ ? ids_[n_ - 1] : -1; }

    // From loop() only. Records of a new run number open that run's file.
    bool append(const RunRec* r, int n) {
        if (!ok_) return false;
        for (int i = 0; i < n; ++i) {
            if (!cur_ || cur_run_ != (long)r[i].run) openRun(r[i].run);
            if (!cur_) return false;
            while (bytes_ + sizeof(RunRec) > LIMIT_BYTES && n_ > 1 && ids_[0] != cur_run_) dropOldest();
            cur_.write((const uint8_t*)&r[i], sizeof(RunRec));
            bytes_ += sizeof(RunRec); sizes_[n_ - 1] += sizeof(RunRec);
        }
        if (millis() - last_sync_ > 2000) { cur_.flush(); last_sync_ = millis(); }  // survives a power cut
        return true;
    }
    void endRun() { if (cur_) { cur_.close(); cur_ = File(); } cur_run_ = -1; }
    bool clear() {
        endRun();
        for (int i = 0; i < n_; ++i) LittleFS.remove(path(ids_[i]).c_str());
        n_ = 0; bytes_ = 0;
        return ok_;
    }
    int modeOf(long run) {
        Iter it; iterBegin(it, run); RunRec r;
        int m = next(it, r) ? r.mode : 0;
        if (it.f) it.f.close();
        return m;
    }
    // Sequential reading of every run (only = -1) or of one run, oldest first.
    void iterBegin(Iter& it, long only) { if (it.f) it.f.close(); it = Iter(); it.only = only; if (cur_) cur_.flush(); }
    bool next(Iter& it, RunRec& r) {
        for (;;) {
            if (!it.f) {
                while (it.idx < n_ && it.only >= 0 && ids_[it.idx] != it.only) ++it.idx;
                if (it.idx >= n_) return false;
                it.f = LittleFS.open(path(ids_[it.idx]).c_str(), "r");
                ++it.idx;
                if (!it.f) continue;
            }
            if (it.f.read((uint8_t*)&r, sizeof r) == sizeof r) return true;
            it.f.close(); it.f = File();
            if (it.only >= 0) return false;
        }
    }

private:
    static const int MAXF = 64;
    bool ok_ = false;
    long ids_[MAXF]; uint32_t sizes_[MAXF];
    int n_ = 0;
    uint32_t bytes_ = 0, last_sync_ = 0;
    File cur_; long cur_run_ = -1;
    static String path(long id) { char b[20]; snprintf(b, sizeof b, "/r/%05ld.bin", id); return String(b); }
    void openRun(long id) {
        endRun();
        int k = -1;
        for (int i = 0; i < n_; ++i) if (ids_[i] == id) k = i;
        if (k < 0) {  // new run: last in the list
            if (n_ == MAXF) dropOldest();
            ids_[n_] = id; sizes_[n_] = 0; ++n_;
        } else if (k != n_ - 1) {  // an older run continued (should not happen): move it to the end
            long i0 = ids_[k]; uint32_t s0 = sizes_[k];
            for (int i = k; i < n_ - 1; ++i) { ids_[i] = ids_[i + 1]; sizes_[i] = sizes_[i + 1]; }
            ids_[n_ - 1] = i0; sizes_[n_ - 1] = s0;
        }
        cur_ = LittleFS.open(path(id).c_str(), "a");
        cur_run_ = id; last_sync_ = millis();
    }
    void dropOldest() {
        if (!n_) return;
        LittleFS.remove(path(ids_[0]).c_str());
        bytes_ -= sizes_[0] < bytes_ ? sizes_[0] : bytes_;
        for (int i = 0; i < n_ - 1; ++i) { ids_[i] = ids_[i + 1]; sizes_[i] = sizes_[i + 1]; }
        --n_;
    }
};
typedef RunFiles RunLog;

static const char* RUN_HEADER =
    "t_ms,run,mode,state,tof_r_mm,tof_f_mm,tof_l_mm,st_r,st_f,st_l,fresh,in_r_m,in_f_m,in_l_m,enc_l_in,enc_r_in,dt_s,"
    "out_l,out_r,speed_scale,cmd_l,cmd_r,vel_l,vel_r,pwm_l,pwm_r,c0,c1,c2,c3,age_r_ms,age_f_ms,age_l_ms,odo_x,odo_y,odo_th,"
    "ctrl_raw_l,ctrl_raw_r";
// Extra, readable columns for a one-run download (/runlog.csv?run=N), by the run's mode (fw::Mode: 1 NN, 2 PID, 3 LF).
// NN: its 5 inputs and 2 outputs (tanh, -1..1); PID / LineFit: c0..c3 under their names.
static inline const char* RunNamedHeader(int mode) {
    switch (mode) {
        case 1: return "nn_in_r,nn_in_f,nn_in_l,nn_in_enc_l,nn_in_enc_r,nn_out_l,nn_out_r";
        case 2: return "pid_err_LminusR_m,pid_integral,pid_deriv,pid_turn_mps";
        case 3: case 7: return "lf_axis_rad,lf_walls_seen,lf_centre_err_m,lf_brake";
        default: return "";
    }
}
static inline int RunNamedRow(char* b, size_t n, const RunRec& r, float nn_max_speed) {
    switch (r.mode) {
        case 1: {
            float ms = nn_max_speed > 0 ? nn_max_speed : 1;
            return snprintf(b, n, ",%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f", r.c[0], r.c[1], r.c[2], r.c[3],
                            (r.enc[1] / ms + 1.0f) * 0.5f, r.raw[0] / ms, r.raw[1] / ms);
        }
        case 2: case 3: case 7: return snprintf(b, n, ",%.6g,%.6g,%.6g,%.6g", r.c[0], r.c[1], r.c[2], r.c[3]);
        default: return snprintf(b, n, "%s", "");
    }
}
static inline int RunRow(char* b, size_t n, const RunRec& r) {
    return snprintf(b, n,
                    "%.3f,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.4g,%.5f,%.5f,%.5f,%.5f,%d,%d,"
                    "%.6g,%.6g,%.6g,%.6g,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.5f,%.5f",
                    r.t_us / 1000.0, r.run, r.mode, r.state, r.mm[0], r.mm[1], r.mm[2], r.st[0], r.st[1], r.st[2], r.fresh,
                    r.in_m[0], r.in_m[1], r.in_m[2], r.enc[0], r.enc[1], r.dt, r.cmd[0], r.cmd[1], r.speed_scale,
                    r.cmd[0] * r.speed_scale, r.cmd[1] * r.speed_scale, r.enc[0], r.enc[1], r.pwm[0], r.pwm[1],
                    r.c[0], r.c[1], r.c[2], r.c[3], r.age_10us[0] / 100.0, r.age_10us[1] / 100.0, r.age_10us[2] / 100.0,
                    r.odo[0], r.odo[1], r.odo[2], r.raw[0], r.raw[1]);
}
