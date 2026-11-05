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

// 7000 records x 100 B = 700 KB (+ the SENSORS log's 600 KB: fits the default 1.5 MB SPIFFS/LittleFS partition).
// ~4.6 min of runs at the measured ~26 Hz control rate; the oldest records are overwritten.
typedef RingLog<RunRec, 7000, 0x324C5552u /* "RUL2": 100-byte records */> RunLog;

// CSV of one record. Column names match the telemetry where the meaning is the same (tools/log_to_replay.py and
// tools/analyze_run.py read both); in_*_m / enc_*_in / dt_s are the exact float inputs (printed with %.9g).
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
        case 3: return "lf_axis_rad,lf_walls_seen,lf_centre_err_m,lf_brake";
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
        case 2: case 3: return snprintf(b, n, ",%.6g,%.6g,%.6g,%.6g", r.c[0], r.c[1], r.c[2], r.c[3]);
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
