/*
  robot_fw - on-board firmware for the Straight_Wall_Project robot (ESP32-WROOM-32D, See-Sys CS-ROB-10).

  Everything runs on the robot: ToF sensing, the outer controller (NN, PID, LineFit or MANUAL), the same
  emergency manoeuvre (stop, reverse, steer away) as the simulator, and a wheel-speed PID per wheel. Parameters are tuned over WiFi (web page
  or TCP) or USB serial with ONE command set, and persist in NVS.

  Tasks (all on core 1; WiFi runs on core 0):
    wheelTask   (prio 4, w_period_ms, default 10 ms)  encoders -> speed PID + feedforward -> PWM. No I2C.
    controlTask (prio 3, ToF data-ready driven)       polls the three VL53L1X (short mode, 20 ms budget,
                                                      back-to-back) every ~1 ms; as soon as all three have a
                                                      fresh sample it runs RobotLogic with the measured dt,
                                                      telemetry (incl. reading ages), calibration, OLED (idle
                                                      only by default; the bus has a single owner).
    loop()      (prio 1)                              serial / TCP / HTTP commands, telemetry output,
                                                      battery, link watchdog.

  Conventions: positive = forward for wheel speeds, targets, encoder counts, telemetry and OLED. The raw
  encoder and motor signs of the board are applied in exactly one place each: readCounts() and setMotor().
  ToF arrays are in SIMULATOR order: 0 = right, 1 = front, 2 = left.

  Libraries (Arduino Library Manager), same as Tom's firmware:
    ESP32Encoder (madhephaestus), VL53L1X (Pololu), Adafruit GFX, Adafruit SH110X.
  Not used any more: ArduPID (replaced by a 20-line PID with feedforward, see wheelTask).
  From the ESP32 core: WiFi, WebServer, Preferences.
*/
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>  // only for HTTP_GET / HTTP_POST / HTTP_ANY; the server is fast_web.h
#include <ESPmDNS.h>
#include <Preferences.h>
#include <ESP32Encoder.h>
#include <VL53L1X.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_system.h"
#include <lwip/sockets.h>
#include <errno.h>

#include "config.h"
#include "model_defaults.h"
#include "nnlf_model.h"    // NN-LineFit weights (tools/gen_nnlf_header.py from docs/results/nnmap_models/nnlf.txt)
#include "nnmap_model.h"   // NN-map weights for THIS firmware's timing (tools/gen_nnmap_header.py --run25)
#include "params.h"
#include "controllers.h"
#include "fast_web.h"
#include "wheel_pid.h"
#include "webpage.h"
#include "calib_types.h"
#include "sensor_log.h"
#include "run_log.h"

using fw::Mode;
using fw::RState;

// ============================================================================================ globals
static Params P;
static volatile bool g_params_dirty = true;   // set by commands, applied by controlTask
static float g_nn_pending[66];
static volatile bool g_nn_pending_flag = false;
static float g_nn_flat[66];                   // current weights (for NNGET / NVS)

static fw::NnCtrl g_nn;
static fw::PidCtrl g_pid;
static fw::LineFitCtrl g_lf;
static fw::MapCtrl g_map;
static fw::NnLfCtrl g_nnlf;  // MODE NN-LineFit: uses g_lf for the line fits (one mode at a time)
static fw::RobotLogic g_logic;

static Preferences prefs;
static ESP32Encoder encL, encR;
static VL53L1X tof[3];
static bool tofOK[3] = {false, false, false};
static const uint8_t TOF_XSHUT[3] = {PIN_XSHUT_RIGHT, PIN_XSHUT_FRONT, PIN_XSHUT_LEFT};
static const uint8_t TOF_ADDR[3] = {TOF_ADDR_RIGHT, TOF_ADDR_FRONT, TOF_ADDR_LEFT};
static const char* TOF_NAME[3] = {"right", "front", "left"};
static Adafruit_SH1106G display(128, 64, &Wire, -1);
static bool oledOK = false;

static FastWeb web(80);  // fast_web.h: many connections, never waits (the core WebServer lagged seconds)
static WiFiServer tcpServer(3333);
static WiFiClient tcpClient;
// STOP fast path, port 81: ANY request to http://<robot>:81/ stops the motors (the web page's STOP button and the
// Space / Esc keys send one, besides /cmd?c=STOP). Why: the WebServer on port 80 serves one connection at a time and
// keeps waiting (up to 5 s) on a connection the browser opened but has not sent a request on yet (browsers open such
// spare connections), so a STOP queued behind it arrived seconds late. This one keeps 4 connections and never waits.
static WiFiServer stopServer(81);
static WiFiClient stopCli[4];
static uint32_t stopCliT[4] = {0, 0, 0, 0};
static void stopTask(void*);  // below loop()
static String g_ip = "-";
static const char* g_reset_why = "?";  // why the robot (re)started: shown in the page header and the log
static const char* resetReasonText() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON: return "power on";
        case ESP_RST_SW: return "software restart (REBOOT)";
        case ESP_RST_PANIC: return "CRASH (firmware panic)";
        case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT: return "CRASH (watchdog: a task hung)";
        case ESP_RST_BROWNOUT: return "BROWNOUT (battery voltage dipped - motors / low battery)";
        case ESP_RST_EXT: return "reset button";
        default: return "other";
    }
}
static String g_wifi_ss, g_wifi_pw;          // the network the robot tries to join (empty = own access point only)
static bool g_wifi_on = true;               // WiFi radio on at all (NVS "wifi_on", default ON). WIFI OFF / WIFI ON + REBOOT
static String g_wifi_ss2, g_wifi_pw2;        // second network (WIFI ALT, kept in NVS only): tried when the first is not there
static volatile uint8_t g_wifi_reason = 0;   // last station disconnect reason (ESP-IDF code), 0 = none yet
static const char* wifiReasonText(uint8_t r) {
    switch (r) {
        case 0: return "none yet";
        case 201: return "NO_AP_FOUND: network not visible (hotspot off, 5 GHz only, or name wrong)";
        case 202: return "AUTH_FAIL: wrong password";
        case 2: case 15: case 204: return "handshake failed (wrong password or WPA3-only hotspot: set WPA2)";
        case 203: return "ASSOC_FAIL: hotspot refused the robot (full? 8 devices max on Windows)";
        case 8: return "left (robot side)";
        case 200: return "beacon timeout (signal lost)";
        default: return "other";
    }
}

// ---- TCP output (bug fix 2026-11-04: the link reset while/after the motors ran) -------------------------
// Before: every line went out through WiFiClient::println(), i.e. two send() calls per line (text, then
// CRLF), each its own TCP segment (NoDelay). Telemetry (20-50 lines/s) + calibration messages made bursts of
// tiny segments. When lwIP ran out of buffers (more likely while the motors run: WiFi retransmissions under
// motor noise / current draw keep segments queued), send() failed with ENOMEM/EAGAIN; the core's
// WiFiClient::write() then gives up and calls stop() for any errno other than EAGAIN, which closes the
// socket with unread data and the PC sees a RESET (WinError 10054). The robot itself keeps running, which
// matches what you saw (no reboot, unsaved params survive).
// Now: all TCP output goes into one buffer and is sent with send(MSG_DONTWAIT) on the socket, in large
// chunks, from loop(). A full lwIP buffer just means "try again next loop"; telemetry is dropped first when
// our own buffer fills (counted in STATUS); the socket is only closed on a real error.
static const size_t TX_N = 8192;
static char* g_tx = (char*)malloc(TX_N);  // heap, not static DRAM (static DRAM is full once BLE is linked in)
static size_t g_tx_len = 0;
static uint32_t g_tx_dropped = 0, g_tx_errors = 0;
static int g_tx_last_errno = 0;
static void tcpQueue(const char* s, size_t n, bool is_telemetry) {
    if (!(tcpClient && tcpClient.connected())) return;
    size_t room = (g_tx ? TX_N : 0) - g_tx_len;
    size_t reserve = is_telemetry ? 2048 : 0;  // keep room for responses and messages
    if (n + reserve > room) { g_tx_dropped++; return; }
    memcpy(g_tx + g_tx_len, s, n); g_tx_len += n;
}
static void tcpQueueLine(const char* s, bool is_telemetry) {
    char line[400];
    size_t n = strnlen(s, sizeof line - 2);
    memcpy(line, s, n); line[n++] = '\n';
    tcpQueue(line, n, is_telemetry);  // one buffer entry per line: text + newline together
}
static void tcpFlush() {
    if (!(tcpClient && tcpClient.connected())) { g_tx_len = 0; return; }
    int fd = tcpClient.fd();
    while (g_tx_len > 0 && fd >= 0) {
        int n = send(fd, g_tx, g_tx_len > 1400 ? 1400 : g_tx_len, MSG_DONTWAIT);
        if (n > 0) { memmove(g_tx, g_tx + n, g_tx_len - n); g_tx_len -= n; continue; }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == ENOMEM || errno == ENOBUFS)) break;  // later
        g_tx_errors++; g_tx_last_errno = errno;
        tcpClient.stop(); g_tx_len = 0;  // a real error: the peer is gone
        break;
    }
}
// Print target for command responses on the TCP link (goes through the same buffer).
struct TcpOut : public Print {
    size_t write(uint8_t c) override { char ch = (char)c; tcpQueue(&ch, 1, false); return 1; }
    size_t write(const uint8_t* b, size_t n) override { tcpQueue((const char*)b, n, false); return n; }
};
static TcpOut g_tcpOut;
#include <esp_heap_caps.h>
#include "ble_link.h"   // Bluetooth Low Energy link (Nordic UART Service, Robot Tuner's UUIDs); USE_BLE 0 = without
#if USE_BLE
static bool g_ble_on = true;  // NVS "ble_on" (default ON): BLE OFF / BLE ON + REBOOT
#endif


// ---- Shared run state (written by commands in loop(), read by the tasks) ----
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static volatile Mode g_mode = Mode::IDLE;     // selected controller
static volatile bool g_run = false;           // a run is active
static volatile bool g_lf_hough = false;   // MODE LFH = Mode::LINEFIT with Hough wall finding (logged as mode 7)
static volatile bool g_lf_ransac = false;  // MODE LF-RANSAC = Mode::LINEFIT with RANSAC line fits (logged as mode 8)
static volatile bool g_start_req = false;     // controlTask resets the logic before the first tick
static volatile uint32_t g_last_link_ms = 0;  // last command/heartbeat (MANUAL watchdog)
static volatile float g_manual_l = 0, g_manual_r = 0;
static volatile float g_battery = 0;
static volatile bool g_tel_serial = false, g_tel_tcp = false, g_tel_ble = false;

// ---- Wheel task interface (indices: 0 = left, 1 = right) ----
struct WheelShared {
    float target_tp[2] = {0, 0};    // ticks per PID period, forward positive
    bool enabled = false;
    bool raw_mode = false;          // calibration: drive raw PWM (forward positive), no PID
    int raw_pwm[2] = {0, 0};
    float meas_t50[2] = {0, 0};     // measured speed shown as ticks per 50 ms (OLED / STATUS, Tom's unit)
    int pwm[2] = {0, 0};            // applied, forward positive
    int fault = 0;                  // 1 = left sign fault, 2 = right
};
static WheelShared W;
// Step-response capture (filled by wheelTask while active)
static const int CAP_N = 200;  // 2 s at the 10 ms PID period
static volatile bool g_cap_active = false;
static volatile int g_cap_n = 0;
static float g_cap_t[CAP_N], g_cap_l[CAP_N], g_cap_r[CAP_N];

// ---- Messages / telemetry from the tasks to loop() ----
struct Line { char s[360]; };
static QueueHandle_t g_msgQ, g_telQ;
static uint32_t g_tel_dropped = 0;
// Web log ring (last lines, with a sequence number so the page can poll for new ones)
static const int LOGN = 48;
static String g_log[LOGN];
static uint32_t g_log_seq = 0;
static String g_last_tel = "";  // latest telemetry line (for /tel)
// Live map for the web page (/map): every control tick's odometry pose + the three ToF ranges, newest MAPN ticks.
// Written by controlTask, read by the /map handler; both copy under the mux (a few dozen bytes).
struct MapTick { uint32_t seq; uint16_t run; uint8_t ok; float x, y, th; uint16_t mm[3]; };  // ok bit k: sensor k fresh + valid return; mm = range after bias
static const int MAPN = 64;   // 2.3 s at 36 ms, 4.4 s at 68 ms: the page polls every 200 ms. Heap, not static (static DRAM is full)
static MapTick* g_map_buf = nullptr;
static uint32_t g_map_seq = 0;  // ticks written so far (entry seq-1 is the newest)

// ---- Profiles (LOAD FINAL / LOAD SENSORS, kept in NVS) ----
// FINAL  : normal driving firmware (NN / PID / LF / MANUAL, calibration).
// SENSORS: sensor + timing test, motors disabled. Each control tick produces a SensRec: streamed as "R," lines
//          while a PC is connected, stored in the flash ring buffer (sensor_log.h) while not.
enum class Profile : uint8_t { FINAL = 0, SENSORS = 1 };
static volatile Profile g_profile = Profile::FINAL;
static QueueHandle_t g_recQ;          // control task -> loop(): SensRec
static QueueHandle_t g_runQ;          // control task -> loop(): RunRec (FINAL profile, every tick of a run)
static RunLog g_rlog;  // run_log.h RunFiles: one append-only file per run
static volatile uint16_t g_run_id = 0; // increments at every START (NVS "runid")
static volatile uint32_t g_run_dropped = 0;
static float g_cterms[4] = {0, 0, 0, 0};  // controller terms of the last tick (OLED / web / run log)
// ---- REACT: reaction-time test (robot drives straight at an angled wall; see handleCommand "REACT") ----------
struct ReactState {
    volatile int phase = 0;          // 0 off, 1 straight (waiting for the error), 2 controller on (waiting for wheels)
    float v = 0.05f, thr_m = 0.015f;
    int base_n = 0; float e0 = 0;    // baseline of L - R over the first ticks
    volatile int dir = 0;            // sign of the commanded turn after the trigger (+1 = left)
    volatile uint32_t t_start_us = 0, t_vis_us = 0, t_tick_us = 0, t_cmd_us = 0, t_pwm_us = 0, t_wheel_us = 0;
    volatile float d0 = 0, pd0 = 0;  // wheel task baselines: measured speed difference, PWM difference
    volatile int wn = 0;
    float cmd_turn = 0;
};
static ReactState g_react;
static uint32_t g_rec_dropped = 0;
static SensLog g_slog;
static volatile uint32_t g_last_serial_rx = 0;  // a serial PC counts as connected while it talks (robot_link sends HB every 1 s)

// ---- Timing stats ----
static volatile uint32_t g_ctrl_compute_us = 0, g_ctrl_period_us = 0, g_ctrl_period_max_us = 0;
static volatile uint32_t g_ctrl_overruns = 0, g_ctrl_ticks = 0;

// ============================================================================================ helpers
static void msg(const char* fmt, ...) {
    Line l;
    va_list ap; va_start(ap, fmt); vsnprintf(l.s, sizeof l.s, fmt, ap); va_end(ap);
    xQueueSend(g_msgQ, &l, 0);
}
static void msgWait(const char* fmt, ...) {  // like msg(), but waits up to 20 ms for queue space
    Line l;
    va_list ap; va_start(ap, fmt); vsnprintf(l.s, sizeof l.s, fmt, ap); va_end(ap);
    xQueueSend(g_msgQ, &l, pdMS_TO_TICKS(20));
}
static inline float mPerTick(int w) {  // w: 0 = left, 1 = right
    return fw::MetersPerTick(P.wheel_diam, P.ticks_rev, w == 0 ? P.wscale_l : P.wscale_r);
}
static inline float pidPeriodS() { return fw::clampv((float)lroundf(P.w_period_ms), 5.0f, 100.0f) / 1000.0f; }
static inline float t50ToMps(int w, float t50) { return fw::TpToMps(t50, mPerTick(w), 0.05f); }
static inline float mpsToTp(int w, float v) { return fw::MpsToTp(v, mPerTick(w), pidPeriodS()); }
static const char* modeName(Mode m) {
    switch (m) { case Mode::NN: return "NN"; case Mode::PID: return "PID"; case Mode::LINEFIT: return g_lf_hough ? "LFH" : g_lf_ransac ? "LF-RANSAC" : "LF"; case Mode::NNMAP: return "MAP"; case Mode::NNLINEFIT: return "NN-LineFit";
                 case Mode::MANUAL: return "MANUAL"; case Mode::CALIB: return "CAL"; default: return "IDLE"; }
}

// ============================================================================================ HAL
// The ONLY place that knows the board's encoder signs: returns counts, forward positive.
static void readCounts(int64_t& l, int64_t& r) {
    l = (int64_t)ENC_LEFT_SIGN * encL.getCount();
    r = (int64_t)ENC_RIGHT_SIGN * encR.getCount();
}
// Tom's drive scheme, unchanged: s >= 0 -> DIR LOW, PWM = s; s < 0 -> DIR HIGH, PWM = PWM_MAX+1 + s.
static void tomMotor(int pwmPin, int dirPin, int s) {
    s = fw::clampv(s, -PWM_MAX, PWM_MAX);
    if (s >= 0) { analogWrite(pwmPin, s); digitalWrite(dirPin, LOW); }
    else { analogWrite(pwmPin, PWM_MAX + 1 + s); digitalWrite(dirPin, HIGH); }
}
// The ONLY place that knows the board's motor signs: fwd > 0 drives the wheel forward.
static void setMotors(int fwdL, int fwdR) {
    tomMotor(PIN_MOTOR_LEFT_PWM, PIN_MOTOR_LEFT_DIR, MOTOR_LEFT_SIGN * fwdL);
    tomMotor(PIN_MOTOR_RIGHT_PWM, PIN_MOTOR_RIGHT_DIR, MOTOR_RIGHT_SIGN * fwdR);
}
static float readBattery() {
    return analogRead(PIN_BATTERY_ADC) / 4095.0f * 3.3f * BATTERY_DIVIDER;
}

// ============================================================================================ params / NVS
static void applyParams() {  // controlTask only
    fw::Mount m[3] = {{TOF_POSE_RIGHT}, {TOF_POSE_FRONT}, {TOF_POSE_LEFT}};
    g_nn.max_speed = P.model_vmax; g_nn.input_range = P.nn_in_range;
    g_pid.max_speed = P.model_vmax; g_pid.kp = P.pid_kp; g_pid.ki = P.pid_ki; g_pid.kd = P.pid_kd;
    g_pid.base_speed_frac = P.pid_base; g_pid.error_clip_m = P.pid_clip; g_pid.integral_limit = P.pid_ilim;
    g_pid.d_filter_alpha = P.pid_dalpha; g_pid.slowdown_frac = P.pid_slow;
    g_pid.gap.on = P.pid_gap > 0.5f; g_pid.gap.width_m = P.bs_width; g_pid.gap.margin_m = P.bs_margin; g_pid.gap.speed_frac = P.bs_frac;
    g_pid.gap_slow = false; g_pid.SetMounts(m);  // SetMounts also sets the gap targets
    g_pid.const_speed = P.speed_mode > 0.5f; g_pid.speed_frac = P.speed_frac; g_pid.v_min = P.v_min;  // also copied into g_lf.fb_pid
    g_lf.SetMounts(m);
    g_lf.k_heading = P.lf_kh; g_lf.k_center = P.lf_kc; g_lf.window_s = P.lf_window_s;
    g_lf.max_speed = P.model_vmax; g_lf.track_width = P.track_w;
    g_lf.base_speed_frac = P.lf_base; g_lf.max_point_range_m = P.lf_maxrange;
    g_lf.max_aim_offset_rad = P.lf_aim_deg * (fw::PI_F / 180.0f);  // same float math as the sim
    g_lf.min_fit_spread_m = P.lf_spread; g_lf.outlier_m = P.lf_outlier; g_lf.acquire_turn_speed = P.lf_acq_turn;
    g_lf.max_parallel_deg = P.lf_parallel; g_lf.max_fit_rms_m = P.lf_rms; g_lf.cone_half_rad = P.lf_cone_deg * (fw::PI_F / 180.0f);
    g_lf.brake_frac = P.lf_brake; g_lf.brake_margin_m = P.lf_brake_m;
    g_lf.front_slow_m = P.lf_front_m; g_lf.front_stop_m = P.lf_fstop_m;
    g_lf.const_speed = P.speed_mode > 0.5f; g_lf.speed_frac = P.speed_frac; g_lf.v_min = P.v_min;
    g_lf.window_m = P.lf_window_m;
    g_lf.use_hough = g_lf_hough;  // MODE LFH: Hough wall finding + its own trained gains
    if (g_lf_hough) { g_lf.k_heading = P.lfh_kh; g_lf.k_center = P.lfh_kc; g_lf.window_m = P.lfh_win_m;
                      g_lf.hough_band_m = P.lfh_band_m; g_lf.hough_search_deg = P.lfh_search; }
    if (g_mode == Mode::NNLINEFIT) { g_lf.use_hough = false; g_lf_ransac = false; g_lf.window_m = NNLF_WINDOW_M; }  // = LfNet.hpp
    g_lf.fit_method = g_lf_ransac ? 2 : 0;  // MODE LF-RANSAC: RANSAC line fits + its own trained gains
    if (g_lf_ransac) { g_lf.k_heading = P.lfr_kh; g_lf.k_center = P.lfr_kc; g_lf.window_m = P.lfr_win_m; g_lf.ransac_thr_m = P.lfr_thr_m; }
    g_lf.fallback_enabled = P.lf_fallback > 0.5f; g_lf.fb_q_low = P.lf_fb_qlo; g_lf.fb_q_high = P.lf_fb_qhi;
    g_lf.fb_pid = g_pid;  // same shaping as the PID controller (clip, integral limit, D filter, slowdown, mounts)
    g_lf.fb_pid.kp = P.lf_fb_kp; g_lf.fb_pid.ki = P.lf_fb_ki; g_lf.fb_pid.kd = P.lf_fb_kd; g_lf.fb_pid.base_speed_frac = P.lf_fb_base;
    // Start rule + min spread per mode (each model chose its own; = BlindStart.hpp / model keys blind_start, min_fit_spread_m)
    bool bs_on = P.lf_bs > 0.5f; g_lf.min_fit_spread_m = P.lf_spread;
    if (g_lf.use_hough) { bs_on = P.lfh_bs > 0.5f; g_lf.min_fit_spread_m = P.lfh_spread; }
    if (g_lf_ransac) { bs_on = P.lfr_bs > 0.5f; g_lf.min_fit_spread_m = P.lfr_spread; }
    if (g_mode == Mode::NNLINEFIT) { bs_on = NNLF_BLIND_START != 0; g_lf.min_fit_spread_m = NNLF_MIN_FIT_SPREAD_M; }
    g_lf.fb_pid.gap.on = bs_on; g_lf.fb_pid.gap_slow = true;
    // NN-map: same values as NNMap/MapBrain.hpp takes from sim_config.txt
    g_map.P.top_speed = P.model_vmax; g_map.P.track_w = P.track_w; g_map.P.omega_max = 2.0f * P.model_vmax / P.track_w;
    for (int i = 0; i < 3; ++i) { g_map.P.sx[i] = m[i].x_m; g_map.P.sy[i] = m[i].y_m; g_map.P.sa[i] = m[i].angle_deg * fw::PI_F / 180.0f; }
    g_nnlf.P = g_map.P;  // NN-LineFit: the NN-map output mapping (LfNet.hpp)
    g_map.P.map_range_m = NNMAP_MAP[0]; g_map.P.norm_m = NNMAP_MAP[1]; g_map.P.step_m = NNMAP_MAP[2]; g_map.P.step_rad = NNMAP_MAP[3];
    fw::LogicParams& lp = g_logic.p;
    lp.dt = TOF_PERIOD_MS / 1000.0f;  // nominal; each Step gets the measured period
    lp.tof_max_range = P.tof_max; lp.tof_min_range = P.tof_min;
    lp.glitch_threshold_m = P.glitch_m; lp.glitch_max_hold_s = P.glitch_hold_s;
    lp.emerg.enabled = P.emerg_on > 0.5f; lp.emerg.front_m = P.emerg_m; lp.emerg.side_m = P.emerg_side_m;
    lp.emerg.stop_s = P.emerg_stop_s; lp.emerg.back_speed = P.emerg_back_v; lp.emerg.turn_frac = P.emerg_turn;
    lp.emerg.back_m = P.emerg_back_m; lp.emerg.turn_max_rad = P.emerg_rot; lp.emerg.max_s = P.emerg_max_s;
    lp.emerg.track_w = P.track_w;
    lp.steer.enabled = P.steer_on > 0.5f; lp.steer.turn_tau_s = P.steer_tau_s;
    lp.steer.turn_accel = P.steer_turn_acc; lp.steer.lin_accel = P.steer_lin_acc; lp.steer.max_step = P.steer_step;
}
// Version of the saved-parameter format. Bump it whenever a parameter changes UNITS or meaning, so values saved
// by an older build are not misread. 2 = wheel PID in ticks per 10 ms (was per 50 ms), seconds-based logic.
static const int PARAMS_VERSION = 5;  // 3 = emergency params replace the scan params, 4 = steering smoothing params, 5 = LineFit front brake + side margin 0.08 (Nov 15)
static void loadParams() {
    ParamsSetDefaults(P);
    prefs.begin("robot", true);
    int saved_version = prefs.getInt("pver", 1);
    if (saved_version != PARAMS_VERSION) {
        bool any = false;
        for (int i = 0; i < N_PARAMS && !any; ++i) any = prefs.isKey(PARAM_DEFS[i].name);
        if (any) Serial.printf("NVS holds values from an older firmware (parameter format %d, this build %d: units changed).\n"
                               "They are IGNORED; the compiled-in defaults are used. SAVE (or DEFAULTS) makes this permanent.\n",
                               saved_version, PARAMS_VERSION);
        prefs.end();
        memcpy(g_nn_flat, DEF_NN_WEIGHTS, sizeof g_nn_flat);
        g_nn.SetFlat(g_nn_flat);
        return;
    }
    int overrides = 0;
    for (int i = 0; i < N_PARAMS; ++i)
        if (prefs.isKey(PARAM_DEFS[i].name)) {
            float v = prefs.getFloat(PARAM_DEFS[i].name, PARAM_DEFS[i].def);
            P.*(PARAM_DEFS[i].field) = v;
            // Saved values win over the compiled-in defaults: say so at boot, so a reflash with new defaults is
            // not silently undone by old NVS values (send DEFAULTS once to drop them all).
            if (fabsf(v - PARAM_DEFS[i].def) > 1e-6f * fmaxf(1.0f, fabsf(PARAM_DEFS[i].def))) {
                if (!overrides++) Serial.println("NVS values overriding the compiled-in defaults (DEFAULTS clears them):");
                Serial.printf("  %-14s %.6g   (compiled default %.6g)\n", PARAM_DEFS[i].name, v, PARAM_DEFS[i].def);
            }
        }
    if (overrides) Serial.printf("%d saved value(s) differ from the defaults of this build.\n", overrides);
    memcpy(g_nn_flat, DEF_NN_WEIGHTS, sizeof g_nn_flat);
    if (prefs.isKey("nnw") && prefs.getBytesLength("nnw") == sizeof g_nn_flat) prefs.getBytes("nnw", g_nn_flat, sizeof g_nn_flat);
    prefs.end();
    g_nn.SetFlat(g_nn_flat);
}
static void saveParams() {
    prefs.begin("robot", false);
    for (int i = 0; i < N_PARAMS; ++i) prefs.putFloat(PARAM_DEFS[i].name, P.*(PARAM_DEFS[i].field));
    prefs.putInt("pver", PARAMS_VERSION);
    prefs.putBytes("nnw", g_nn_flat, sizeof g_nn_flat);
    prefs.end();
}
static void resetDefaults() {
    prefs.begin("robot", false);
    String ss = prefs.getString("ssid", ""), pw = prefs.getString("pass", "");  // keep WiFi credentials + mode
    float sta = prefs.getFloat("wifi_sta", 1.0f); uint32_t wv = prefs.getUInt("wifi_v", 0);
    prefs.clear();
    if (ss.length()) { prefs.putString("ssid", ss); prefs.putString("pass", pw); }
    prefs.putFloat("wifi_sta", sta); if (wv) prefs.putUInt("wifi_v", wv);
    prefs.end();
    ParamsSetDefaults(P);
    memcpy(g_nn_pending, DEF_NN_WEIGHTS, sizeof g_nn_pending);
    g_nn_pending_flag = true;
    g_params_dirty = true;
}

// ============================================================================================ stop / start
static void stopAll(const char* why) {
    portENTER_CRITICAL(&mux);
    g_run = false; g_start_req = false;
    W.enabled = false; W.raw_mode = false; W.target_tp[0] = W.target_tp[1] = 0;
    g_manual_l = g_manual_r = 0;
    portEXIT_CRITICAL(&mux);
    g_cap_active = false;
    if (why) msg("STOPPED: %s", why);
}

// ============================================================================================ wheel task
// Speed PID per wheel in ticks/50ms units (Tom's units, so his gains carry over at any period).
//   pwm = ff_static*sign(target) + ff_gain*target + Kp*e + Ki*sum(e*dt/50ms) + Kd*de/(dt/50ms)
// A zero target gives zero PWM and clears the integrator: no chatter around a deadband any more.
static void wheelTask(void*) {
    TickType_t last = xTaskGetTickCount();
    int64_t prev[2] = {0, 0};
    readCounts(prev[0], prev[1]);
    fw::WheelPid pid[2];  // shared with the simulator (wheel_pid.h)
    int wrong_dir[2] = {0, 0};
    uint32_t t0 = millis();
    for (;;) {
        int period = fw::clampv((int)lroundf(P.w_period_ms), 5, 100);
        float k50 = period / 50.0f;  // this period in units of 50 ms (only for the ticks/50ms display)
        int64_t c[2]; readCounts(c[0], c[1]);
        float meas[2];
        for (int w = 0; w < 2; ++w) { meas[w] = (float)(c[w] - prev[w]); prev[w] = c[w]; }  // ticks per period

        WheelShared s;
        portENTER_CRITICAL(&mux); s = W; portEXIT_CRITICAL(&mux);
        int out[2] = {0, 0};
        fw::WheelPidGains g;
        g.kp = P.w_kp; g.ki = P.w_ki; g.kd = P.w_kd; g.ff_static = P.ff_static; g.ff_gain = P.ff_gain;
        g.ff_static_rev = P.ff_static_rev; g.ff_gain_rev = P.ff_gain_rev;
        g.pwm_limit = P.pwm_limit; g.pwm_max = PWM_MAX;
        for (int w = 0; w < 2; ++w) {
            if (s.raw_mode) { out[w] = s.raw_pwm[w]; pid[w].Reset(); continue; }
            float tgt = s.target_tp[w];
            out[w] = pid[w].Step(g, s.enabled, tgt, meas[w]);
            float u = (float)out[w];
            // Sign fault: driving one way for > 0.5 s while the encoder clearly turns the other way.
            if (fabsf(u) > P.ff_static && meas[w] * tgt < 0 && fabsf(meas[w]) > 3 * k50) {  // > 3 ticks/50ms
                if (++wrong_dir[w] * period > 500) { s.fault = w + 1; }
            } else wrong_dir[w] = 0;
        }
        if (s.fault) { out[0] = out[1] = 0; }
        setMotors(out[0], out[1]);
        // REACT: baseline while straight, then the first PWM change and the first wheel speed change toward the turn.
        if (g_react.phase == 1) {
            float k = 1.0f / (g_react.wn < 20 ? ++g_react.wn : 20);
            g_react.d0 = g_react.d0 + k * ((meas[1] - meas[0]) - g_react.d0);
            g_react.pd0 = g_react.pd0 + k * ((out[1] - out[0]) - g_react.pd0);
        } else if (g_react.phase == 2) {
            uint32_t now = (uint32_t)esp_timer_get_time();
            if (!g_react.t_pwm_us && ((out[1] - out[0]) - g_react.pd0) * g_react.dir > 6) g_react.t_pwm_us = now;
            if (g_react.t_pwm_us && !g_react.t_wheel_us && ((meas[1] - meas[0]) - g_react.d0) * g_react.dir > 3.0f) g_react.t_wheel_us = now;
        }

        portENTER_CRITICAL(&mux);
        W.meas_t50[0] = meas[0] / k50; W.meas_t50[1] = meas[1] / k50; W.pwm[0] = out[0]; W.pwm[1] = out[1];
        if (s.fault && !W.fault) { W.fault = s.fault; W.enabled = false; g_run = false; }
        portEXIT_CRITICAL(&mux);
        if (s.fault && wrong_dir[s.fault - 1]) {
            msg("SIGN FAULT: %s wheel turns opposite to its command. Check MOTOR_*_SIGN / ENC_*_SIGN (CAL DIR). Motors off.",
                s.fault == 1 ? "left" : "right");
            wrong_dir[0] = wrong_dir[1] = 0;
        }
        if (g_cap_active && g_cap_n < CAP_N) {
            int n = g_cap_n;
            g_cap_t[n] = (millis() - t0) / 1000.0f; g_cap_l[n] = meas[0]; g_cap_r[n] = meas[1];
            g_cap_n = n + 1;
        } else t0 = millis();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(period));
    }
}
static void setTargetsMps(float vl, float vr, bool enable) {
    float tl = mpsToTp(0, vl), tr = mpsToTp(1, vr);
    portENTER_CRITICAL(&mux);
    W.target_tp[0] = tl; W.target_tp[1] = tr; W.enabled = enable; W.raw_mode = false;
    portEXIT_CRITICAL(&mux);
}
static void setRawPwm(int l, int r) {
    portENTER_CRITICAL(&mux);
    W.raw_mode = true; W.raw_pwm[0] = l; W.raw_pwm[1] = r; W.enabled = false;
    portEXIT_CRITICAL(&mux);
}

// ============================================================================================ ToF
static void initTof() {
    for (int k = 0; k < 3; ++k) { pinMode(TOF_XSHUT[k], OUTPUT); digitalWrite(TOF_XSHUT[k], LOW); }
    delay(10);
    for (int k = 0; k < 3; ++k) {  // release one at a time, give each its own address (Tom's sequence)
        digitalWrite(TOF_XSHUT[k], HIGH);
        delay(10);
        tof[k].setTimeout(100);
        if (!tof[k].init()) {
            Serial.printf("ToF %s init FAILED (XSHUT GPIO %d)\n", TOF_NAME[k], TOF_XSHUT[k]);
            digitalWrite(TOF_XSHUT[k], LOW);
            continue;
        }
        tof[k].setAddress(TOF_ADDR[k]);
        tof[k].setDistanceMode(TOF_DISTANCE_MODE == 0 ? VL53L1X::Short : TOF_DISTANCE_MODE == 1 ? VL53L1X::Medium : VL53L1X::Long);
        if (!tof[k].setMeasurementTimingBudget(TOF_TIMING_BUDGET_US))
            Serial.printf("ToF %s: timing budget %d us rejected\n", TOF_NAME[k], TOF_TIMING_BUDGET_US);
        tofOK[k] = true;
        Serial.printf("ToF %s at 0x%02X\n", TOF_NAME[k], TOF_ADDR[k]);
    }
    for (int k = 0; k < 3; ++k) if (tofOK[k]) tof[k].startContinuous(TOF_PERIOD_MS);
}
struct TofSample { uint16_t mm[3]; uint8_t status[3]; uint8_t fresh; float m[3]; uint32_t t_us[3]; };
static TofSample g_tofs = {{1300, 1300, 1300}, {255, 255, 255}, 0, {1.3f, 1.3f, 1.3f}, {0, 0, 0}};
// Reads every sensor that has a new sample (data-ready polled over I2C: the GPIO1 interrupt pins are not wired)
// and marks it fresh; the fresh mask is cleared after each control tick. A non-valid range status, or a
// reading beyond the short-mode range, counts as "no return" = tof_max, the sim's dropout semantics.
static void pollTof() {
    for (int k = 0; k < 3; ++k) {
        if (!tofOK[k]) { g_tofs.status[k] = 254; g_tofs.m[k] = P.tof_max; continue; }
        if (tof[k].dataReady()) {
            g_tofs.t_us[k] = (uint32_t)esp_timer_get_time();
            uint16_t mm = tof[k].read(false);
            g_tofs.mm[k] = mm;
            g_tofs.status[k] = (uint8_t)tof[k].ranging_data.range_status;
            g_tofs.fresh |= 1 << k;
            bool valid = tof[k].ranging_data.range_status == VL53L1X::RangeValid;
            const float bias[3] = {P.tof_bias_r, P.tof_bias_f, P.tof_bias_l};  // calibration f: reading - true
            float m = mm / 1000.0f - bias[k];
            g_tofs.m[k] = (valid && m < P.tof_max) ? m : P.tof_max;
        }
    }
}

// ============================================================================================ OLED
static void drawOled(float vl_t, float vr_t) {
    if (!oledOK) return;
    char b[32];
    display.clearDisplay();
    display.setTextSize(1); display.setTextColor(SH110X_WHITE);
    display.setCursor(0, 0);
    snprintf(b, sizeof b, "%-6s %-4s %4.1fV", modeName(g_mode), g_run ? "RUN" : "stop", (float)g_battery);
    display.print(b);
    if (g_run) {  // run page: state, controller terms, wheel target vs measured (m/s)
        static const char* ST[3] = {"nav", "E-STOP", "E-REV"};
        float tl = g_logic.v_l * P.speed_scale, tr = g_logic.v_r * P.speed_scale;
        display.setCursor(0, 11);
        snprintf(b, sizeof b, "%s L%3u F%3u R%3u", ST[(int)g_logic.state % 3], g_tofs.mm[2] / 10, g_tofs.mm[1] / 10, g_tofs.mm[0] / 10);
        display.print(b);
        display.setCursor(0, 22);
        if (g_mode == Mode::PID) snprintf(b, sizeof b, "e%+.3f i%+.3f", g_cterms[0], g_cterms[1]);
        else if (g_mode == Mode::LINEFIT) snprintf(b, sizeof b, "ax%+.2f ce%+.3f", g_cterms[0], g_cterms[2]);
        else snprintf(b, sizeof b, "in %.2f %.2f %.2f", g_cterms[0], g_cterms[1], g_cterms[2]);
        display.print(b);
        display.setCursor(0, 33);
        snprintf(b, sizeof b, "tgtL%+.3f R%+.3f", tl, tr); display.print(b);
        display.setCursor(0, 44);
        snprintf(b, sizeof b, "msrL%+.3f R%+.3f", t50ToMps(0, vl_t), t50ToMps(1, vr_t)); display.print(b);
        display.setCursor(0, 55);
        snprintf(b, sizeof b, "run%u %lums ovr%lu", (unsigned)g_run_id, (unsigned long)(g_ctrl_period_us / 1000), (unsigned long)g_ctrl_overruns);
        display.print(b);
        display.display();
        return;
    }
    display.setCursor(0, 11);
    snprintf(b, sizeof b, "L%4u F%4u R%4u", g_tofs.mm[2], g_tofs.mm[1], g_tofs.mm[0]);
    display.print(b);
    display.setCursor(0, 22);
    snprintf(b, sizeof b, "Lw%+5.0ft %+5.2fm/s", vl_t, t50ToMps(0, vl_t));
    display.print(b);
    display.setCursor(0, 32);
    snprintf(b, sizeof b, "Rw%+5.0ft %+5.2fm/s", vr_t, t50ToMps(1, vr_t));
    display.print(b);
    display.setCursor(0, 43);
    display.print(g_ip);
    display.setCursor(0, 54);
    if (W.fault) display.print("SIGN FAULT - see log");
    else if (g_battery < BATTERY_LOW_V && g_battery > 1.0f) display.print("LOW BATTERY");
    else { snprintf(b, sizeof b, "st%d %lums ovr%lu", (int)g_logic.state, (unsigned long)(g_ctrl_period_us / 1000),
                    (unsigned long)g_ctrl_overruns); display.print(b); }
    display.display();
}

// ============================================================================================ calibration
static CalState C;
static volatile bool g_cal_req = false;
static CalState g_cal_req_state;

static void addSugg(const char* n, float v) {
    for (int i = 0; i < C.n_sugg; ++i)  // a newer value for the same parameter replaces the old one
        if (!strncmp(C.sugg_name[i], n, 15)) { C.sugg_val[i] = v; C.has_sugg = true; return; }
    if (C.n_sugg >= 4) { msg("CAL: too many suggestions, %s %.6g not stored (CAL APPLY the others first)", n, v); return; }
    strncpy(C.sugg_name[C.n_sugg], n, 15); C.sugg_name[C.n_sugg][15] = 0; C.sugg_val[C.n_sugg++] = v; C.has_sugg = true;
}
// Called every tick of DRIVE / SPIN / STEP: counts ticks with a wheel at the PWM clamp. At the clamp the wheel
// PID has no authority left and the wheel runs open loop at whatever speed the motor gives in that direction.
static void calCountSaturation() {
    WheelShared ws; portENTER_CRITICAL(&mux); ws = W; portEXIT_CRITICAL(&mux);
    C.run_n++;
    if (abs(ws.pwm[0]) >= (int)P.pwm_limit - 1 || abs(ws.pwm[1]) >= (int)P.pwm_limit - 1) C.sat_n++;
}
static float calSatFrac() { return C.run_n ? (float)C.sat_n / C.run_n : 0.0f; }
static void calEnd(const char* why) {
    C.type = Cal::NONE;
    setTargetsMps(0, 0, false);
    portENTER_CRITICAL(&mux); W.raw_mode = false; portEXIT_CRITICAL(&mux);
    g_cap_active = false;
    if (g_mode == Mode::CALIB) { g_run = false; g_mode = Mode::IDLE; }
    if (why) msg("CAL: %s", why);
    if (C.has_sugg) {
        for (int i = 0; i < C.n_sugg; ++i) msg("CAL suggestion: SET %s %.6g", C.sugg_name[i], C.sugg_val[i]);
        msg("CAL: send 'CAL APPLY' to use these (then SAVE to keep them)");
    }
}
// Runs inside controlTask every tick while a calibration is active. enc: this tick's speeds (m/s).
static void calTick(float encl, float encr, const int64_t cnt[2]) {
    uint32_t now = millis();
    uint32_t el = now - C.t0;
    switch (C.type) {
    case Cal::TICKS:  // motors off; the user turns each wheel one revolution by hand
        if (now - C.tlast > 500) {
            C.tlast = now;
            msg("CAL TICKS: left %lld  right %lld  (send CAL END when both wheels made exactly 1 turn)",
                (long long)(cnt[0] - C.c0[0]), (long long)(cnt[1] - C.c0[1]));
        }
        break;
    case Cal::DIR: {  // short forward pulse per wheel, check that the encoder agrees
        int w = C.phase / 2;
        if (C.phase % 2 == 0) {
            C.c0[0] = cnt[0]; C.c0[1] = cnt[1];
            int p = (int)fw::minv(P.ff_static + 30.0f, (float)PWM_MAX);
            setRawPwm(w == 0 ? p : 0, w == 1 ? p : 0);
            C.t0 = now; C.phase++;
        } else if (el > 400) {
            setRawPwm(0, 0);
            long long d = cnt[w] - C.c0[w];
            msg("CAL DIR: %s wheel forward pulse -> encoder %+lld : %s", w == 0 ? "left" : "right", d,
                d > 5 ? "OK" : (d < -5 ? "WRONG SIGN (flip motor_*_sign or enc_*_sign in robot_hardware.txt)" : "did not move (raise ff_static? battery?)"));
            C.phase++;
            if (C.phase >= 4) calEnd("DIR done");
        }
        break;
    }
    case Cal::DRIVE: {  // drive C.arg metres straight on the encoders
        float dl = (cnt[0] - C.c0[0]) * mPerTick(0), dr = (cnt[1] - C.c0[1]) * mPerTick(1);
        float d = 0.5f * (dl + dr);
        calCountSaturation();
        if (d >= C.arg) {
            C.dticks[0] = cnt[0] - C.c0[0]; C.dticks[1] = cnt[1] - C.c0[1];
            msg("CAL DRIVE done: ticks L %lld R %lld, encoder distance L %.4f R %.4f m (target %.3f m), at the PWM clamp %.0f %% of the time",
                (long long)C.dticks[0], (long long)C.dticks[1], dl, dr, C.arg, 100 * calSatFrac());
            if (calSatFrac() > 0.1f) msg("CAL DRIVE: WARNING the wheels ran at the PWM clamp: lower cal_speed (now %.3f m/s)", P.cal_speed);
            msg("CAL DRIVE: measure the real distance D (m) and, if the robot turned, its rotation (deg, + = left).");
            msg("           then send: CAL DIST <D> [rot_deg]");
            calEnd(nullptr);  // stopped; C.dticks stay for CAL DIST
            break;
        }
        float slow = (C.arg - d) < 0.05f ? 0.5f : 1.0f;
        float v = P.cal_speed * slow, corr = 2.0f * (dl - dr);  // hold heading on the encoder difference
        setTargetsMps(v - corr, v + corr, true);
        break;
    }
    case Cal::SPIN: {  // spin C.arg turns CCW measured by the encoders
        float dl = (cnt[0] - C.c0[0]) * mPerTick(0), dr = (cnt[1] - C.c0[1]) * mPerTick(1);
        float rot = (dr - dl) / P.track_w;  // rotation is right for any motion (no slip): difference of the arcs
        float goal = C.arg * 2.0f * fw::PI_F;
        calCountSaturation();
        if (rot >= goal) {
            C.enc_rot = rot; C.dticks[0] = cnt[0] - C.c0[0]; C.dticks[1] = cnt[1] - C.c0[1];
            setTargetsMps(0, 0, false);
            // A spin in place moves both wheels the same distance in opposite directions. Asymmetry = the robot
            // also translated (it circled around a point off the axle), which scrubs the wheels sideways.
            float asym = fabsf(dl + dr) / fw::maxv(1e-6f, fabsf(dl) + fabsf(dr));
            C.trusted = asym < 0.05f && calSatFrac() < 0.1f;
            msg("CAL SPIN done: encoders say %.3f turns (ticks L %lld R %lld) with track_w %.4f m; asymmetry %.1f %%, "
                "at the PWM clamp %.0f %% of the time -> %s", rot / (2 * fw::PI_F), (long long)C.dticks[0], (long long)C.dticks[1],
                P.track_w, 100 * asym, 100 * calSatFrac(), C.trusted ? "OK" : "UNTRUSTED (lower cal_turn, check CAL FF REV)");
            msg("CAL SPIN: count the REAL turns (e.g. 4.95) and send: CAL TURNS <real_turns>");
            calEnd(nullptr);  // C.enc_rot stays for CAL TURNS
            break;
        }
        float slow = (goal - rot) < 0.3f ? 0.5f : 1.0f;
        // Hold the spin symmetric: if the two wheels' distances do not cancel (net forward/backward drift),
        // bias both targets against the drift (same idea as DRIVE's heading hold).
        float v = P.cal_turn * slow, drift = 2.0f * (dl + dr);
        setTargetsMps(-v - drift, v - drift, true);
        break;
    }
    case Cal::MAXSPEED:  // full duty forward for 1 s, wheels in the air
        if (C.phase == 0) { setRawPwm(PWM_MAX, PWM_MAX); C.phase = 1; }
        if (C.phase == 1 && el >= 500) { C.c0[0] = cnt[0]; C.c0[1] = cnt[1]; C.tlast = now; C.phase = 2; }
        if (C.phase == 2 && el >= 1000) {
            float dt = (now - C.tlast) / 1000.0f;
            float vl = (cnt[0] - C.c0[0]) * mPerTick(0) / dt, vr = (cnt[1] - C.c0[1]) * mPerTick(1) / dt;
            msg("CAL MAXSPEED: left %.3f m/s, right %.3f m/s at PWM %d (mean of the last 0.5 s)", vl, vr, PWM_MAX);
            addSugg("max_speed", fw::minv(vl, vr));
            calEnd("MAXSPEED done");
        }
        break;
    case Cal::FF:  // PWM sweep in the air: start PWM and PWM-per-speed slope
        if (now - C.tlast >= 300) {
            C.tlast = now;
            if (C.phase > 0) {
                // Speeds in ticks per 50 ms (start threshold 1 tick/50ms, slope converted to per PID period below).
                float t50[2] = {C.dir * encl * 0.05f / mPerTick(0), C.dir * encr * 0.05f / mPerTick(1)};  // |speed| for REV
                msg("CAL FF%s: pwm %3d  left %6.2f  right %6.2f ticks/50ms", C.dir < 0 ? " REV" : "", C.pwm, t50[0], t50[1]);
                for (int w = 0; w < 2; ++w) {
                    if (C.best_static[w] < 0 && t50[w] >= 1.0f) C.best_static[w] = C.pwm;
                    if (t50[w] >= 2.0f) { C.sx[w] += t50[w]; C.sy[w] += C.pwm; C.sxx[w] += t50[w] * t50[w]; C.sxy[w] += t50[w] * C.pwm; C.sn[w]++; }
                }
                C.pwm += 5;
            }
            C.phase = 1;
            if (C.pwm > (int)P.pwm_limit) {
                float st = fw::maxv(C.best_static[0], C.best_static[1]);
                float g = 0; int k = 0;
                for (int w = 0; w < 2; ++w) if (C.sn[w] >= 3) {
                    float den = C.sn[w] * C.sxx[w] - C.sx[w] * C.sx[w];
                    if (den > 0) { g += (C.sn[w] * C.sxy[w] - C.sx[w] * C.sy[w]) / den; ++k; }
                }
                const bool rev = C.dir < 0;
                if (k) msg("CAL FF%s: slope %.4f PWM per tick/50ms (= %.4f per tick/%d ms)", rev ? " REV" : "", g / k, g / k / (pidPeriodS() / 0.05f), (int)lroundf(P.w_period_ms));
                if (st >= 0) addSugg(rev ? "ff_static_rev" : "ff_static", st);
                if (k) addSugg(rev ? "ff_gain_rev" : "ff_gain", g / k / (pidPeriodS() / 0.05f));  // PWM per tick/50ms -> per tick/period
                calEnd("FF sweep done");
                break;
            }
            setRawPwm((int)(C.dir * C.pwm), (int)(C.dir * C.pwm));
        }
        break;
    case Cal::STEP:
    case Cal::AUTOTUNE: {
        // phase 0: settle at 0 (0.6 s) -> 1: step, capture 1.5 s -> 2: evaluate
        if (C.phase == 0) {
            setTargetsMps(0, 0, true);
            if (el > 600) {
                if (C.type == Cal::AUTOTUNE) { P.w_kp = C.at_cand[0]; P.w_ki = C.at_cand[1]; P.w_kd = C.at_cand[2]; }
                g_cap_n = 0; g_cap_active = true;
                setTargetsMps(C.arg, C.arg, true);
                C.phase = 1; C.t0 = now;
            }
        } else if (C.phase == 1) calCountSaturation();
        if (C.phase == 1 && (el > 1500 || g_cap_n >= CAP_N)) {
            g_cap_active = false;
            setTargetsMps(0, 0, true);
            float tgt[2] = {mpsToTp(0, C.arg), mpsToTp(1, C.arg)};  // capture is in ticks per PID period
            fw::StepMetrics M[2] = {fw::ComputeStepMetrics(g_cap_t, g_cap_l, g_cap_n, tgt[0]),
                                    fw::ComputeStepMetrics(g_cap_t, g_cap_r, g_cap_n, tgt[1])};
            float r[2] = {M[0].rise, M[1].rise}, o[2] = {M[0].over, M[1].over}, tau[2] = {M[0].tau, M[1].tau}, ss[2] = {M[0].ss, M[1].ss};
            if (C.type == Cal::STEP) {
                for (int i = 0; i < g_cap_n; ++i) msgWait("S,%.3f,%.2f,%.2f", g_cap_t[i], g_cap_l[i], g_cap_r[i]);
                msg("CAL STEP %.2f m/s (= %.1f/%.1f ticks/period): rise L %.3fs R %.3fs, overshoot L %.0f%% R %.0f%%, "
                    "tau63 L %.3fs R %.3fs, steady L %.1f R %.1f", C.arg, tgt[0], tgt[1], r[0], r[1], o[0], o[1], tau[0], tau[1], ss[0], ss[1]);
                msg("CAL STEP: tau63 is the sim's motor_tau_s (error_params.txt) for this wheel PID tuning");
                if (calSatFrac() > 0.1f)
                    msg("CAL STEP: WARNING at the PWM clamp %.0f %% of the time: this was an OPEN-LOOP motor step, not a PID step "
                        "(target above what the wheels can do). Lower cal_step.", 100 * calSatFrac());
                calEnd("STEP done");
            } else {
                // cost: rise time, plus a heavy penalty for overshoot above 2 % and for steady-state error
                float cost = fw::StepCost(M[0], tgt[0]) + fw::StepCost(M[1], tgt[1]);  // same objective as tools/wheelsim
                // A trial that never reaches 90 % of the target has no rise time: its cost only measures how far
                // short it fell, which does not depend on the gains when the wheels sit at the clamp. Such a
                // trial must not win (before: all 14 trials scored ~4.64 and noise picked kp 0.24).
                bool valid = r[0] >= 0 && r[1] >= 0 && calSatFrac() < 0.1f;
                if (!valid) cost = 1e6f;
                C.sat_n = C.run_n = 0;
                msg("CAL AUTOTUNE %d: kp %.3f ki %.4f kd %.3f -> rise %.3f/%.3f s, over %.0f/%.0f %%, cost %.3f",
                    C.at_iter, C.at_cand[0], C.at_cand[1], C.at_cand[2], r[0], r[1], o[0], o[1], cost);
                // Require a real improvement (1 %) so measurement noise does not walk the gains around.
                if (cost < C.at_best_cost * 0.99f) { C.at_best_cost = cost; memcpy(C.at_best, C.at_cand, sizeof C.at_best); }
                // coordinate search: kp x {0.6,0.8,1.25,1.6,2.0}, then kd x {0,0.5,2,4}, then ki x {0,0.5,2,4}
                static const float KPM[5] = {0.6f, 0.8f, 1.25f, 1.6f, 2.0f};
                static const float KM[4] = {0.0f, 0.5f, 2.0f, 4.0f};
                C.at_iter++;
                int it = C.at_iter - 1;  // candidate index after the baseline
                memcpy(C.at_cand, C.at_best, sizeof C.at_cand);
                if (it < 5) C.at_cand[0] = C.at_best[0] * KPM[it];
                else if (it < 9) C.at_cand[2] = (C.at_best[2] > 0 ? C.at_best[2] : DEF_WHEEL_KD) * KM[it - 5];
                else if (it < 13) C.at_cand[1] = (C.at_best[1] > 0 ? C.at_best[1] : 0.001f) * KM[it - 9];
                else {
                    // Restore the gains it started with; the result is a SUGGESTION (CAL APPLY), like every other CAL.
                    P.w_kp = C.at_orig[0]; P.w_ki = C.at_orig[1]; P.w_kd = C.at_orig[2]; C.at_done = true;
                    if (C.at_best_cost >= 1e5f) {
                        calEnd("AUTOTUNE failed: no trial reached 90 % of the step target without saturating. "
                               "Lower cal_step (it must be well below max_speed) and check pwm_limit. Gains unchanged.");
                        break;
                    }
                    msg("CAL AUTOTUNE best: kp %.4f ki %.5f kd %.4f (cost %.3f). Gains restored; CAL APPLY to use them, then SAVE.",
                        C.at_best[0], C.at_best[1], C.at_best[2], C.at_best_cost);
                    C.n_sugg = 0;
                    addSugg("w_kp", C.at_best[0]); addSugg("w_ki", C.at_best[1]); addSugg("w_kd", C.at_best[2]);
                    calEnd("AUTOTUNE done");
                    break;
                }
                C.phase = 0; C.t0 = now;
            }
        }
        break;
    }
    case Cal::TOF:  // C.tof_target fresh readings per sensor
        for (int k = 0; k < 3; ++k) {
            if (!(g_tofs.fresh & (1 << k)) || C.tcnt[k] + C.tdrop[k] >= C.tof_target) continue;
            if (g_tofs.status[k] != VL53L1X::RangeValid) { C.tdrop[k]++; continue; }
            uint16_t mm = g_tofs.mm[k];
            C.tsum[k] += mm; C.tsq[k] += (double)mm * mm; C.tcnt[k]++;
            if (mm < C.tmin[k]) C.tmin[k] = mm;
            if (mm > C.tmax[k]) C.tmax[k] = mm;
        }
        {
            bool done = true;
            for (int k = 0; k < 3; ++k) if (tofOK[k] && C.tcnt[k] + C.tdrop[k] < C.tof_target) done = false;
            if (done || el > 60000) {
                for (int k = 0; k < 3; ++k) {
                    int n = C.tcnt[k];
                    double mean = n ? C.tsum[k] / n : 0, sd = n > 1 ? sqrt(fw::maxv(0.0, (C.tsq[k] - n * mean * mean) / (n - 1))) : 0;
                    msg("CAL TOF %-5s n %d mean %.1f mm std %.2f mm min %u max %u dropouts %d (%.1f%%)%s", TOF_NAME[k], n, mean, sd,
                        n ? C.tmin[k] : 0, n ? C.tmax[k] : 0, C.tdrop[k], 100.0 * C.tdrop[k] / fw::maxv(1, n + C.tdrop[k]), "");
                    if (C.arg > 0 && n) msg("CAL TOF %-5s bias vs %.0f mm: %+.1f mm", TOF_NAME[k], C.arg, mean - C.arg);
                }
                calEnd("TOF done (log telemetry with tools/robot_link.py for the full error_params.txt fit)");
            }
        }
        break;
    default: break;
    }
}

// ============================================================================================ control task
static int64_t g_cnt_prev[2] = {0, 0};
static float g_odo[3] = {0, 0, 0};
static uint32_t g_run_t0 = 0;

static void controlTask(void*) {
    uint32_t prev_start = (uint32_t)esp_timer_get_time(), last_oled = 0, tick = 0;
    readCounts(g_cnt_prev[0], g_cnt_prev[1]);
    uint8_t ok_mask = (tofOK[0] ? 1 : 0) | (tofOK[1] ? 2 : 0) | (tofOK[2] ? 4 : 0);
    for (;;) {
        // Wait for a complete fresh set: poll data-ready about every 1 ms. If a sensor stops answering, run
        // anyway after 3 ToF periods with the old sample (its age shows it in the telemetry).
        pollTof();
        uint32_t t_start = (uint32_t)esp_timer_get_time();
        bool complete = ok_mask && (g_tofs.fresh & ok_mask) == ok_mask;
        bool timeout = (t_start - prev_start) > (uint32_t)TOF_PERIOD_MS * 3000u;
        // Pace the tick to ctrl_min_ms (default 36 ms = one new ToF reading per tick, the tick NN-map was trained at,
        // docs/results/nnmap_36ms). run25's ticks were 68 ms (slow flash saves stretched them); 68 restores that.
        // While waiting, pollTof() keeps replacing the samples, so the tick uses the newest ones.
        bool early = (t_start - prev_start) < (uint32_t)(P.ctrl_min_ms * 1000.0f);
        if ((!complete || early) && !timeout) { vTaskDelay(1); continue; }
        uint32_t per = t_start - prev_start;
        g_ctrl_period_us = per;
        if (per > g_ctrl_period_max_us) g_ctrl_period_max_us = per;
        if (per > (uint32_t)(fmaxf((float)TOF_PERIOD_MS, P.ctrl_min_ms) * 1500.0f)) g_ctrl_overruns++;  // 1.5x the intended tick
        prev_start = t_start;
        const float dt = fw::clampv(per / 1e6f, 0.005f, 0.2f);  // the controller integrates over the real period
        uint32_t age_us[3];
        for (int k = 0; k < 3; ++k) age_us[k] = t_start - g_tofs.t_us[k];  // since data-ready seen (+ budget/2 exposure)

        if (g_params_dirty) { g_params_dirty = false; applyParams(); }
        // Hand stop (no WiFi needed): cover all three ToF with a hand -> every raw reading under hand_stop_mm for 3
        // ticks in a row (~0.2 s) stops the run. Raw mm, whatever the range status: a covered VL53L1X is below its
        // 4 cm minimum and often flags the reading invalid. Only sensors with a new sample this tick count.
        {
            static int hand_n = 0;
            bool all = P.hand_stop_mm > 0.0f && g_run && ok_mask == 7 && (g_tofs.fresh & 7) == 7;
            for (int k = 0; all && k < 3; ++k) all = g_tofs.mm[k] < P.hand_stop_mm;
            hand_n = all ? hand_n + 1 : 0;
            if (hand_n >= 3) { hand_n = 0; stopAll("hand stop (all ToF covered)"); }
        }
        // Calibration requests from commands (loop()) are taken over here, so C has one writer while active.
        if (g_cal_req) {
            CalState old = C;
            C = g_cal_req_state;
            g_cal_req = false;
            if (old.type == Cal::AUTOTUNE && !old.at_done) {  // aborted: restore the gains it was trying
                P.w_kp = old.at_orig[0]; P.w_ki = old.at_orig[1]; P.w_kd = old.at_orig[2];
                msg("CAL AUTOTUNE aborted: wheel gains restored");
            }
            if (C.type == Cal::NONE && !C.has_sugg && old.has_sugg) { C.has_sugg = true; C.n_sugg = old.n_sugg;
                memcpy(C.sugg_name, old.sugg_name, sizeof C.sugg_name); memcpy(C.sugg_val, old.sugg_val, sizeof C.sugg_val); }
            if (C.type == Cal::NONE || C.type == Cal::TICKS) {
                if (!C.dticks[0] && !C.dticks[1]) { C.dticks[0] = old.dticks[0]; C.dticks[1] = old.dticks[1]; }
                if (C.enc_rot <= 0) { C.enc_rot = old.enc_rot; C.trusted = old.trusted; }
            }
            if (C.type == Cal::NONE && g_mode == Mode::CALIB) g_mode = Mode::IDLE;
        }
        if (g_nn_pending_flag) { memcpy(g_nn_flat, g_nn_pending, sizeof g_nn_flat); g_nn.SetFlat(g_nn_flat); g_nn_pending_flag = false; }

        int64_t cnt[2]; readCounts(cnt[0], cnt[1]);
        float encl = (cnt[0] - g_cnt_prev[0]) * mPerTick(0) / dt;  // motion of the tick just finished
        float encr = (cnt[1] - g_cnt_prev[1]) * mPerTick(1) / dt;
        g_cnt_prev[0] = cnt[0]; g_cnt_prev[1] = cnt[1];

        // Start of a run: reset the logic (exactly like Robot::Reset) and the odometry.
        if (g_start_req) {
            g_start_req = false;
            g_logic.mode = g_mode;
            g_logic.Reset();
            g_odo[0] = g_odo[1] = g_odo[2] = 0;
            g_run_t0 = millis();
            portENTER_CRITICAL(&mux); W.fault = 0; portEXIT_CRITICAL(&mux);
        }
        // Odometry (telemetry / replay): same integration as LineFit
        {
            float v = 0.5f * (encl + encr), w = (encr - encl) / P.track_w;
            g_odo[0] += v * cosf(g_odo[2]) * dt; g_odo[1] += v * sinf(g_odo[2]) * dt;
            g_odo[2] = fw::LineFitCtrl::Wrap(g_odo[2] + w * dt);
        }
        {   // live map tick (pose after this tick's motion, ranges of this tick's sample set)
            MapTick t; t.run = g_run_id; t.x = g_odo[0]; t.y = g_odo[1]; t.th = g_odo[2]; t.ok = 0;
            for (int k = 0; k < 3; ++k) {
                t.mm[k] = (uint16_t)fw::clampv(g_tofs.m[k] * 1000.0f + 0.5f, 0.0f, 65535.0f);
                if ((g_tofs.fresh & (1 << k)) && g_tofs.status[k] == VL53L1X::RangeValid && g_tofs.m[k] < P.tof_max) t.ok |= 1 << k;
            }
            if (g_map_buf) { portENTER_CRITICAL(&mux); t.seq = g_map_seq; g_map_buf[g_map_seq % MAPN] = t; g_map_seq++; portEXIT_CRITICAL(&mux); }
        }

        // MANUAL link watchdog: no command or heartbeat for link_to_s -> stop.
        if (g_run && g_mode == Mode::MANUAL && (millis() - g_last_link_ms) > (uint32_t)(P.link_to_s * 1000)) {
            stopAll("link lost (no command for > link_to_s)");
        }

        if (g_profile == Profile::SENSORS && g_run) stopAll("SENSORS profile: motors disabled");
        Mode m = g_run ? g_mode : Mode::IDLE;
        g_logic.mode = (m == Mode::CALIB) ? Mode::IDLE : m;
        g_logic.manual_l = g_manual_l; g_logic.manual_r = g_manual_r;
        g_logic.Step(g_tofs.m, encl, encr, dt);

        if (C.type != Cal::NONE) calTick(encl, encr, cnt);
        else if (g_run && m != Mode::CALIB) setTargetsMps(g_logic.v_l * P.speed_scale, g_logic.v_r * P.speed_scale, true);
        else if (!g_run) setTargetsMps(0, 0, false);

        // ---- SENSORS profile: one record per tick for loop() (stream to the PC or store in flash)
        if (g_profile == Profile::SENSORS) {
            SensRec r;
            r.t_us = t_start; r.period_us = per; r.fresh = g_tofs.fresh; r.pad[0] = r.pad[1] = 0;
            for (int k = 0; k < 3; ++k) {
                r.mm[k] = g_tofs.mm[k]; r.st[k] = g_tofs.status[k];
                r.age_10us[k] = (uint16_t)fw::minv<uint32_t>(age_us[k] / 10u, 65535u);
            }
            r.enc_mms[0] = (int16_t)fw::clampv(encl * 1000.0f, -32000.0f, 32000.0f);
            r.enc_mms[1] = (int16_t)fw::clampv(encr * 1000.0f, -32000.0f, 32000.0f);
            if (xQueueSend(g_recQ, &r, 0) != pdTRUE) g_rec_dropped++;
        }

        // Controller terms of this tick (telemetry c0..c3, run log, OLED, web)
        {
            float* c = g_cterms; c[0] = c[1] = c[2] = c[3] = 0;
            if (m == Mode::NN) { for (int i = 0; i < 4; ++i) c[i] = g_logic.nn_in[i]; }
            else if (m == Mode::PID) { c[0] = g_pid.last_err; c[1] = g_pid.integral; c[2] = g_pid.d_filtered; c[3] = g_pid.last_turn; }
            else if (m == Mode::NNMAP) { c[0] = 1.0f / (1.0f + expf(-g_map.out[0])); c[1] = tanhf(g_map.out[1]); c[2] = g_map.in.n; c[3] = g_map.mem.oth; }
            else if (m == Mode::NNLINEFIT) { c[0] = 1.0f / (1.0f + expf(-g_nnlf.out[0])); c[1] = tanhf(g_nnlf.out[1]); c[2] = g_lf.axis_known ? g_lf.axis : NAN; c[3] = g_lf.walls_seen; }
            else if (m == Mode::LINEFIT) { c[0] = g_lf.axis_known ? g_lf.axis : NAN; c[1] = g_lf.walls_seen; c[2] = g_lf.last_centre_err; c[3] = g_lf.last_brake; }
        }
        // ---- REACT test: straight until the side error changes, then the controller; the wheel task times the response
        if (g_react.phase && g_run) {
            float e = g_logic.dists[2] - g_logic.dists[0];
            if (g_react.phase == 1) {
                if (g_react.base_n < 5) { g_react.e0 += e / 5.0f; g_react.base_n++; }
                else if (fabsf(e - g_react.e0) > g_react.thr_m) {
                    // The newer of the two side samples showed it; its exposure centre was budget/2 before data-ready.
                    uint32_t rdy = (int32_t)(g_tofs.t_us[0] - g_tofs.t_us[2]) > 0 ? g_tofs.t_us[0] : g_tofs.t_us[2];
                    g_react.t_vis_us = rdy - TOF_TIMING_BUDGET_US / 2;
                    g_react.t_tick_us = t_start;
                    g_react.cmd_turn = 0.5f * (g_logic.v_r - g_logic.v_l);
                    g_react.dir = g_react.cmd_turn >= 0 ? 1 : -1;
                    g_react.t_cmd_us = (uint32_t)esp_timer_get_time();
                    g_react.phase = 2;
                }
                if (g_react.phase == 1) setTargetsMps(g_react.v, g_react.v, true);  // still blind: straight
            }
            bool done = g_react.phase == 2 && (g_react.t_wheel_us || (uint32_t)esp_timer_get_time() - g_react.t_tick_us > 1500000u);
            if (g_logic.dists[1] < 0.08f || (uint32_t)esp_timer_get_time() - g_react.t_start_us > 10000000u || done) {
                if (g_react.phase == 2) {
                    auto ms = [](uint32_t a, uint32_t b) { return b ? (int32_t)(b - a) / 1000.0f : NAN; };
                    msg("REACT: error %.0f mm seen; turn cmd %+.3f m/s. exposure->tick %.1f ms, tick->cmd %.1f ms, cmd->PWM %.1f ms, "
                        "PWM->wheel speed %.1f ms. TOTAL exposure->wheels respond %.1f ms",
                        fabsf(e - g_react.e0) * 1000, g_react.cmd_turn, ms(g_react.t_vis_us, g_react.t_tick_us),
                        ms(g_react.t_tick_us, g_react.t_cmd_us), ms(g_react.t_cmd_us, g_react.t_pwm_us),
                        ms(g_react.t_pwm_us, g_react.t_wheel_us), ms(g_react.t_vis_us, g_react.t_wheel_us));
                } else msg("REACT: aborted (no error seen before the wall / timeout). Place the robot ~0.5 m from a wall at 10-30 deg.");
                g_react.phase = 0;
                stopAll("REACT done");
            }
        }
        // ---- FINAL profile: every tick of a run goes to the flash run log (independent of WiFi)
        WheelShared ws; portENTER_CRITICAL(&mux); ws = W; portEXIT_CRITICAL(&mux);
        if (g_profile == Profile::FINAL && g_run && m != Mode::CALIB) {
            RunRec r;
            r.t_us = t_start; r.run = g_run_id; r.mode = (m == Mode::LINEFIT && g_lf_hough) ? 7 : (m == Mode::LINEFIT && g_lf_ransac) ? 8 : (uint8_t)m; r.state = (uint8_t)g_logic.state;
            for (int k = 0; k < 3; ++k) {
                r.in_m[k] = g_tofs.m[k]; r.mm[k] = g_tofs.mm[k]; r.st[k] = g_tofs.status[k];
                r.age_10us[k] = (uint16_t)fw::minv<uint32_t>(age_us[k] / 10u, 65535u);
            }
            r.enc[0] = encl; r.enc[1] = encr; r.dt = dt; r.cmd[0] = g_logic.v_l; r.cmd[1] = g_logic.v_r;
            for (int k = 0; k < 4; ++k) r.c[k] = g_cterms[k];
            r.pwm[0] = (int16_t)ws.pwm[0]; r.pwm[1] = (int16_t)ws.pwm[1]; r.fresh = g_tofs.fresh; r.speed_scale = P.speed_scale;
            r.odo[0] = g_odo[0]; r.odo[1] = g_odo[1]; r.odo[2] = g_odo[2];
            r.raw[0] = g_logic.raw_l; r.raw[1] = g_logic.raw_r;
            if (xQueueSend(g_runQ, &r, 0) != pdTRUE) g_run_dropped++;
        }

        // ---- telemetry
        uint32_t compute_us = (uint32_t)esp_timer_get_time() - t_start;
        g_ctrl_compute_us = compute_us;
        int div = fw::clampv((int)lroundf(P.tel_div), 1, 100);
        if (tick % div == 0) {
            float c[16] = {0};
            if (m == Mode::NN) { for (int i = 0; i < 5; ++i) c[i] = g_logic.nn_in[i]; }
            else if (m == Mode::PID) { c[0] = g_pid.last_err; c[1] = g_pid.integral; c[2] = g_pid.d_filtered; c[3] = g_pid.last_turn; }
            else if (m == Mode::NNMAP) { c[0] = 1.0f / (1.0f + expf(-g_map.out[0])); c[1] = tanhf(g_map.out[1]); c[2] = g_map.in.n; c[3] = g_map.mem.oth; }
            else if (m == Mode::NNLINEFIT) { c[0] = 1.0f / (1.0f + expf(-g_nnlf.out[0])); c[1] = tanhf(g_nnlf.out[1]); c[2] = g_lf.axis_known ? g_lf.axis : NAN; c[3] = g_lf.walls_seen; }
            else if (m == Mode::LINEFIT) {
                const fw::Line2* L[2] = {&g_lf.left_line, &g_lf.right_line};
                c[0] = g_lf.axis_known ? g_lf.axis : NAN; c[1] = g_lf.walls_seen; c[2] = g_lf.last_centre_err; c[3] = g_lf.last_brake;
                for (int k = 0; k < 2; ++k) {
                    c[4 + 6 * k] = L[k]->ok; c[5 + 6 * k] = L[k]->cx; c[6 + 6 * k] = L[k]->cy;
                    c[7 + 6 * k] = L[k]->dx; c[8 + 6 * k] = L[k]->dy; c[9 + 6 * k] = L[k]->spread;
                }
            }
            Line l;
            int n = snprintf(l.s, sizeof l.s,
                "T,%lu,%lu,%s,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%lld,%lld,%.4f,%.4f,%.4f,%.4f,%d,%d,%.2f,%.4f,%.4f,%.4f",
                (unsigned long)(millis() - g_run_t0), (unsigned long)tick, modeName(m), (int)g_logic.state, (int)g_run,
                g_tofs.mm[0], g_tofs.mm[1], g_tofs.mm[2], g_tofs.status[0], g_tofs.status[1], g_tofs.status[2],
                (unsigned)(g_logic.dists[0] * 1000), (unsigned)(g_logic.dists[1] * 1000), (unsigned)(g_logic.dists[2] * 1000),
                g_tofs.fresh, (long long)cnt[0], (long long)cnt[1], encl, encr,
                g_logic.v_l * P.speed_scale, g_logic.v_r * P.speed_scale, ws.pwm[0], ws.pwm[1], (float)g_battery,
                g_odo[0], g_odo[1], g_odo[2]);
            for (int i = 0; i < 16 && n < (int)sizeof l.s - 12; ++i) n += snprintf(l.s + n, sizeof l.s - n, ",%.4g", c[i]);
            snprintf(l.s + n, sizeof l.s - n, ",%lu,%lu,%.1f,%.1f,%.1f", (unsigned long)compute_us, (unsigned long)g_ctrl_period_us,
                     age_us[0] / 1000.0f, age_us[1] / 1000.0f, age_us[2] / 1000.0f);
            if (xQueueSend(g_telQ, &l, 0) != pdTRUE) g_tel_dropped++;
        }

        // ---- OLED (same task: single I2C owner). A redraw takes ~25 ms of I2C = more than one 20 ms ToF period,
        // so while running it is off by default (oled_run_ms 0); idle it refreshes every 200 ms.
        uint32_t oled_ms = g_run ? (uint32_t)P.oled_run_ms : 200;
        g_tofs.fresh = 0;  // this set is used; wait for the next one
        if (oled_ms > 0 && millis() - last_oled >= oled_ms) { last_oled = millis(); drawOled(ws.meas_t50[0], ws.meas_t50[1]); }

        ++tick; g_ctrl_ticks = tick;
    }
}
static const char* TEL_HEADER =
    "H,t_ms,tick,mode,state,run,tof_r_mm,tof_f_mm,tof_l_mm,st_r,st_f,st_l,filt_r_mm,filt_f_mm,filt_l_mm,fresh,"
    "ticks_l,ticks_r,vel_l,vel_r,cmd_l,cmd_r,pwm_l,pwm_r,bat,odo_x,odo_y,odo_th,"
    "c0,c1,c2,c3,c4,c5,c6,c7,c8,c9,c10,c11,c12,c13,c14,c15,compute_us,period_us,age_r_ms,age_f_ms,age_l_ms";

// ============================================================================================ commands
// One command set for Serial, TCP (port 3333) and the web page (/cmd?c=...). Output goes to `out`.
static const char* HELP_TEXT =
    "HELP | STATUS | MODE NN|PID|LF|LFH|LF-RANSAC|MAP|NN-LINEFIT|MANUAL | START [FORCE] | STOP | CUT (new log segment, keeps driving) | M <v_l> <v_r> (m/s, MANUAL) | HB\n"
    "GET [name] | SET <name> <value> | SAVE | LOAD | DEFAULTS | PARAMS (json)\n"
    "NNW <66 numbers or a pasted best_robot_model.txt> | NNGET\n"
    "TEL ON|OFF (this link) | TELHDR\n"
    "CAL DIR | CAL TICKS | CAL END | CAL DRIVE <m> | CAL DIST <m> [rot_deg] | CAL SPIN <turns> | CAL TURNS <real>\n"
    "CAL MAXSPEED | CAL FF | CAL STEP [m/s] | CAL AUTOTUNE [m/s] | CAL TOF [n] [true_mm] | CAL APPLY | CAL STOP\n"
    "PING (-> PONG usb|wifi|bluetooth) | BLE ON|OFF (+ REBOOT) | BLE STATUS\n"
    "WIFI ON (default) | WIFI OFF (+ REBOOT) | WIFI AP | WIFI STA <ssid> <password> | WIFI ALT <ssid> <password> (2nd network) | WIFI ALT OFF | WIFI STATUS | WIFI SCAN | REBOOT\n"
    "LOAD FINAL | LOAD SENSORS (sensor/timing test, motors off) | PROFILE | LOG STATUS|SUMMARY|GET|CLEAR [RUN|SENS]\n"
    "REACT [v_mps] [thr_mm] (reaction-time test: robot ~0.5 m from a wall at 10-30 deg, MODE NN|PID|LF)\n"
    "Positive = forward everywhere. ToF order in telemetry: right, front, left.";

static bool batteryOk() { return g_battery >= BATTERY_LOW_V; }

static bool g_cal_ff_rev = false;  // set by "CAL FF REV" just before startCal
static bool startCal(Cal type, float arg, float arg2, Print& out) {
    if (g_run && g_mode != Mode::CALIB) { out.println("ERR stop the run first"); return false; }
    CalState s; s.type = type; s.arg = arg; s.t0 = s.tlast = millis();
    int64_t c[2]; readCounts(c[0], c[1]); s.c0[0] = c[0]; s.c0[1] = c[1];
    s.dir = g_cal_ff_rev ? -1.0f : 1.0f;
    if (type == Cal::AUTOTUNE) {
        s.at_cand[0] = s.at_orig[0] = P.w_kp; s.at_cand[1] = s.at_orig[1] = P.w_ki; s.at_cand[2] = s.at_orig[2] = P.w_kd;
    }
    if (type == Cal::TOF) {  // arg = true distance (mm, 0 = unknown), arg2 = samples per sensor
        for (int k = 0; k < 3; ++k) { s.tmin[k] = 65535; s.tmax[k] = 0; }
        s.tof_target = arg2 > 0 ? (int)arg2 : 200;
    }
    setTargetsMps(0, 0, false);
    while (g_cal_req) delay(1);  // previous request not taken over yet
    g_cal_req_state = s;
    g_mode = Mode::CALIB; g_run = (type != Cal::TICKS && type != Cal::TOF);  // no motors for TICKS / TOF
    g_cal_req = true;
    return true;
}

static void parseNnWeights(const char* text, Print& out) {
    // Accepts the raw 66 numbers or a whole best_robot_model.txt (topology line + header line + weights).
    float v[80]; int n = 0;
    const char* p = text;
    while (*p && n < 80) {
        while (*p && !(isdigit((unsigned char)*p) || *p == '-' || *p == '+' || *p == '.')) {
            if (isalpha((unsigned char)*p)) { while (*p && !isspace((unsigned char)*p)) ++p; } else ++p;  // skip words
        }
        if (!*p) break;
        char* e; float x = strtof(p, &e);
        if (e == p) { ++p; continue; }
        v[n++] = x; p = e;
    }
    const float* w = v;
    float in_range = -1;
    if (n == 72 && v[0] == 5 && v[1] == 8 && v[2] == 2) { w = v + 5; n = 66; in_range = v[71]; }  // + input_range
    else if (n == 71 && v[0] == 5 && v[1] == 8 && v[2] == 2) { w = v + 5; n = 66; in_range = 4.0f; }  // topology + header
    else if (n == 69) { w = v + 2; n = 66; in_range = v[68]; }
    else if (n == 68) { w = v + 2; n = 66; in_range = 4.0f; }                                  // old file: header + weights
    if (n != 66) { out.printf("ERR expected 66 weights, got %d numbers\n", n); return; }
    memcpy(g_nn_pending, w, sizeof g_nn_pending);
    if (in_range > 0) { P.nn_in_range = in_range; g_params_dirty = true; }  // a model file says how it was trained
    g_nn_pending_flag = true;
    out.println("OK NN weights loaded (SAVE to keep them)");
}

static void printStatus(Print& out) {
    WheelShared ws; portENTER_CRITICAL(&mux); ws = W; portEXIT_CRITICAL(&mux);
    out.printf("mode %s run %d state %d battery %.2f V%s ip %s\n", modeName(g_mode), (int)g_run, (int)g_logic.state,
               (float)g_battery, batteryOk() ? "" : " LOW", g_ip.c_str());
    out.printf("tof mm right %u front %u left %u (status %u %u %u, sensors ok %d%d%d)\n", g_tofs.mm[0], g_tofs.mm[1], g_tofs.mm[2],
               g_tofs.status[0], g_tofs.status[1], g_tofs.status[2], tofOK[0], tofOK[1], tofOK[2]);
    out.printf("wheels ticks/50ms L %.1f R %.1f = %.3f / %.3f m/s, pwm %d %d, fault %d\n", ws.meas_t50[0], ws.meas_t50[1],
               t50ToMps(0, ws.meas_t50[0]), t50ToMps(1, ws.meas_t50[1]), ws.pwm[0], ws.pwm[1], ws.fault);
    out.printf("ToF ages at the last tick: data-ready seen %lu/%lu/%lu us ago (R/F/L), + %d ms half budget\n",
               (unsigned long)((uint32_t)esp_timer_get_time() - g_tofs.t_us[0]), (unsigned long)((uint32_t)esp_timer_get_time() - g_tofs.t_us[1]),
               (unsigned long)((uint32_t)esp_timer_get_time() - g_tofs.t_us[2]), TOF_TIMING_BUDGET_US / 2000);
    out.printf("profile %s, sensor log %lu records\n", g_profile == Profile::SENSORS ? "SENSORS (motors disabled)" : "FINAL",
               (unsigned long)g_slog.count());
    out.printf("tcp: %s, tx buffered %u B, dropped %lu, send errors %lu (last errno %d)\n", (tcpClient && tcpClient.connected()) ? "connected" : "none",
               (unsigned)g_tx_len, (unsigned long)g_tx_dropped, (unsigned long)g_tx_errors, g_tx_last_errno);
#if USE_BLE
    if (g_ble_on) out.printf("ble %s: %s, mtu %u, tx %lu B in %lu notifications, dropped %lu, rx %lu B, connects %lu\n", g_ble.name,
                             g_ble.connected() ? "connected" : "advertising", (unsigned)g_ble.mtu, (unsigned long)g_ble.tx_bytes,
                             (unsigned long)g_ble.tx_notes, (unsigned long)g_ble.tx_dropped, (unsigned long)g_ble.rx_bytes, (unsigned long)g_ble.connects);
    else out.println("ble: OFF (BLE ON + REBOOT)");
#endif
    out.printf("heap free %u B (lowest since boot %u B, largest block %u B)\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
               (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
    out.printf("control loop (ToF data-ready): period %lu us (max %lu), compute %lu us, overruns %lu, ticks %lu, telemetry dropped %lu\n",
               (unsigned long)g_ctrl_period_us, (unsigned long)g_ctrl_period_max_us, (unsigned long)g_ctrl_compute_us,
               (unsigned long)g_ctrl_overruns, (unsigned long)g_ctrl_ticks, (unsigned long)g_tel_dropped);
}

// Print target that collects into a String (HTTP responses)
struct StrPrint : public Print {
    String s;
    size_t write(uint8_t c) override { s += (char)c; return 1; }
    size_t write(const uint8_t* b, size_t n) override { s.concat((const char*)b, n); return n; }
};

static void logLine(const char* s);  // defined with loop()
// ---- SENSORS profile: LOG GET (paced from loop(), so the TCP buffer never overflows) ----------------------
static bool g_get_active = false, g_get_tcp = false;
static uint32_t g_get_i = 0, g_get_n = 0;
static File g_get_file;
static void startLogGet(bool on_tcp) {
    if (g_get_active) g_get_file.close();
    g_get_file = g_slog.openRead();
    g_get_active = (bool)g_get_file; g_get_tcp = on_tcp; g_get_i = 0; g_get_n = g_slog.count();
    char b[64]; snprintf(b, sizeof b, "LOG BEGIN %lu", (unsigned long)g_get_n);
    if (on_tcp) { tcpQueueLine(b, false); tcpQueueLine((String("LH,") + SENS_HEADER).c_str(), false); }
    else { Serial.println(b); Serial.print("LH,"); Serial.println(SENS_HEADER); }
}
static void serviceLogGet() {
    if (!g_get_active) return;
    char b[220];
    for (int k = 0; k < 64 && g_get_i < g_get_n; ++k) {  // a bounded batch per loop()
        if (g_get_tcp ? (g_tx_len > TX_N / 2) : (Serial.availableForWrite() < 200)) return;  // wait for room
        SensRec r;
        if (!g_slog.read(g_get_file, g_get_i++, r)) break;
        b[0] = 'L'; b[1] = ',';
        SensRow(b + 2, sizeof b - 2, r);
        if (g_get_tcp) tcpQueueLine(b, false); else Serial.println(b);
    }
    if (g_get_i >= g_get_n) {
        g_get_file.close(); g_get_active = false;
        char e[48]; snprintf(e, sizeof e, "LOG END %lu", (unsigned long)g_get_n);
        if (g_get_tcp) tcpQueueLine(e, false); else Serial.println(e);
    }
}
// ---- FINAL profile: LOG GET of the run log (paced like the sensor log)
static bool g_rget_active = false, g_rget_tcp = false;
static uint32_t g_rget_i = 0, g_rget_n = 0;
static RunLog::Iter g_rget_it;
static void startRunGet(bool on_tcp) {
    g_rlog.iterBegin(g_rget_it, -1);
    g_rget_active = true; g_rget_tcp = on_tcp; g_rget_i = 0; g_rget_n = g_rlog.count();
    char b[64]; snprintf(b, sizeof b, "RLOG BEGIN %lu", (unsigned long)g_rget_n);
    if (on_tcp) { tcpQueueLine(b, false); tcpQueueLine((String("RLH,") + RUN_HEADER).c_str(), false); }
    else { Serial.println(b); Serial.print("RLH,"); Serial.println(RUN_HEADER); }
}
static void serviceRunGet() {
    if (!g_rget_active) return;
    char b[400];
    for (int k = 0; k < 32 && g_rget_i < g_rget_n; ++k) {
        if (g_rget_tcp ? (g_tx_len > TX_N / 2) : (Serial.availableForWrite() < 380)) return;
        RunRec r;
        if (!g_rlog.next(g_rget_it, r)) { g_rget_n = g_rget_i; break; }
        ++g_rget_i;
        b[0] = 'R'; b[1] = 'L'; b[2] = ',';
        RunRow(b + 3, sizeof b - 3, r);
        if (g_rget_tcp) tcpQueueLine(b, false); else Serial.println(b);
    }
    if (g_rget_i >= g_rget_n) {
        if (g_rget_it.f) g_rget_it.f.close();
        g_rget_active = false;
        char e[48]; snprintf(e, sizeof e, "RLOG END %lu", (unsigned long)g_rget_n);
        if (g_rget_tcp) tcpQueueLine(e, false); else Serial.println(e);
    }
}
// Run records -> flash, in batches (never from the control task).
static void serviceRunRecords() {
    static RunRec batch[16];
    static int nb = 0;
    static uint32_t last_flush = 0;
    RunRec r;
    while (xQueueReceive(g_runQ, &r, 0) == pdTRUE) {
        batch[nb++] = r;
        if (nb == 16) { g_rlog.append(batch, nb); nb = 0; last_flush = millis(); }
    }
    if (nb && (millis() - last_flush > 500 || !g_run)) { g_rlog.append(batch, nb); nb = 0; last_flush = millis(); }
    if (!g_run && !nb && uxQueueMessagesWaiting(g_runQ) == 0) g_rlog.endRun();  // run over: close its file
}
static bool pcPresent() {
    return (tcpClient && tcpClient.connected()) || (millis() - g_last_serial_rx < 3000);
}
// Prints the summary to every link (serial, TCP, web log), e.g. right after the PC reconnects.
static void broadcastSummary() {
    StrPrint sp;
    g_slog.summary(sp, TOF_TIMING_BUDGET_US / 1000.0f);
    int from = 0;
    for (int i = 0; i <= (int)sp.s.length(); ++i)
        if (i == (int)sp.s.length() || sp.s[i] == '\n') {
            if (i > from) logLine(sp.s.substring(from, i).c_str());
            from = i + 1;
        }
}
// Drains the control task's records: stream them while a PC is connected, store them in flash otherwise.
static void serviceSensorRecords() {
    static bool was_present = false;
    static SensRec batch[32];
    static int nb = 0;
    static uint32_t last_flush = 0;
    bool present = pcPresent();
    if (g_profile == Profile::SENSORS && present && !was_present) {
        if (nb) { g_slog.append(batch, nb); nb = 0; }
        if (g_slog.count()) broadcastSummary();  // what happened while we were away
        logLine((String("RH,") + SENS_HEADER).c_str());
    }
    was_present = present;
    SensRec r;
    char b[220];
    while (xQueueReceive(g_recQ, &r, 0) == pdTRUE) {
        if (present) {
            b[0] = 'R'; b[1] = ',';
            SensRow(b + 2, sizeof b - 2, r);
            if (tcpClient && tcpClient.connected()) tcpQueueLine(b, true);
            if (millis() - g_last_serial_rx < 3000 && Serial.availableForWrite() > (int)strlen(b) + 2) Serial.println(b);
        } else {
            batch[nb++] = r;
            if (nb == 32) { g_slog.append(batch, nb); nb = 0; last_flush = millis(); }
        }
    }
    if (nb && millis() - last_flush > 1000) { g_slog.append(batch, nb); nb = 0; last_flush = millis(); }
}

// Strict number parsing: "5CAL" is NOT 5 (before, atof() silently ran "CAL SPIN 5CAL TOF 300 200" as SPIN 5).
static bool num(const char* t, float& v) {
    if (!t || !*t) return false;
    char* e; v = strtof(t, &e);
    return e != t && *e == 0 && isfinite(v);
}
static void handleCommand(String line, Print& out, bool* tel_flag) {
    line.trim();
    if (!line.length()) return;
    g_last_link_ms = millis();
    String up = line; up.toUpperCase();
    char buf[400]; strncpy(buf, line.c_str(), sizeof buf - 1); buf[sizeof buf - 1] = 0;
    char* save = nullptr;
    char* cmd = strtok_r(buf, " \t", &save);
    String C0 = String(cmd); C0.toUpperCase();
    auto arg = [&]() -> char* { return strtok_r(nullptr, " \t", &save); };

    if (C0 == "HELP" || C0 == "?") { out.println(HELP_TEXT); return; }
    if (C0 == "HB") return;  // heartbeat: silent (robot_link sends one every second)
    if (C0 == "PING") {  // = Robot Tuner: which link is this?
        const char* via = &out == (Print*)&g_tcpOut ? "wifi" : &out == (Print*)&Serial ? "usb" : "web";
#if USE_BLE
        if (&out == (Print*)&g_bleOut) via = "bluetooth";
#endif
        out.printf("PONG %s\n", via); return;
    }
#if USE_BLE
    if (C0 == "BLE") {
        char* a = arg(); String s2 = a ? String(a) : String("STATUS"); s2.toUpperCase();
        if (s2 == "ON" || s2 == "OFF") {
            prefs.begin("robot", false); prefs.putUInt("ble_on", s2 == "ON" ? 1 : 0); prefs.end();
            out.printf("OK Bluetooth %s after REBOOT\n", s2 == "ON" ? "ON" : "OFF"); return;
        }
        out.printf("ble %s, %s\n", g_ble_on ? g_ble.name : "OFF", g_ble.connected() ? "connected" : "not connected"); return;
    }
#endif
    if (C0 == "STOP" || C0 == "S") {
        stopAll("STOP command");
        if (C.type != Cal::NONE) { while (g_cal_req) delay(1); g_cal_req_state = CalState(); g_cal_req = true; }
        out.println("OK stopped"); return;
    }
    if (C0 == "STATUS") { printStatus(out); return; }
    if (C0 == "MODE") {
        char* a = arg(); if (!a) { out.printf("mode %s\n", modeName(g_mode)); return; }
        String s = String(a); s.toUpperCase();
        if (g_run) stopAll("mode change");
        if (s == "NN") g_mode = Mode::NN; else if (s == "PID") g_mode = Mode::PID;
        else if (s == "LF" || s == "LINEFIT" || s == "LFH" || s == "HOUGH" || s == "LF-RANSAC" || s == "LFR" || s == "RANSAC") {
            g_mode = Mode::LINEFIT; g_lf_hough = (s == "LFH" || s == "HOUGH");
            g_lf_ransac = (s == "LF-RANSAC" || s == "LFR" || s == "RANSAC"); g_params_dirty = true;
        } else if (s == "MANUAL") g_mode = Mode::MANUAL;
        else if (s == "MAP" || s == "NNMAP") {
            if (!NNMAP_TRAINED) { out.println("ERR no trained NN-map model in this build (tools/gen_nnmap_header.py)"); return; }
            g_mode = Mode::NNMAP;
        }
        else if (s == "NN-LINEFIT" || s == "NNLF" || s == "NNLINEFIT") {
            if (!NNLF_TRAINED) { out.println("ERR no trained NN-LineFit model in this build (tools/gen_nnlf_header.py)"); return; }
            g_mode = Mode::NNLINEFIT; g_lf_hough = false; g_lf_ransac = false; g_params_dirty = true;
        }
        else if (s == "IDLE") g_mode = Mode::IDLE; else { out.println("ERR unknown mode"); return; }
        out.printf("OK mode %s\n", modeName(g_mode)); return;
    }
    // CUT (or LOG CUT): end the current log segment and start a new one WITHOUT stopping (the run goes on). The web
    // page then downloads the finished segment. Each segment is one "run" number in the flash run log.
    if (C0 == "CUT" || up == "LOG CUT") {
        if (!g_run) { out.println("ERR no run active (the log of the last run is complete: download it)"); return; }
        uint16_t ended = g_run_id;
        g_run_id = g_run_id + 1;
        prefs.begin("robot", false); prefs.putUInt("runid", g_run_id); prefs.end();
        out.printf("OK CUT log %u ended, log %u continues\n", (unsigned)ended, (unsigned)g_run_id);
        msg("log cut: run %u ended, run %u continues", (unsigned)ended, (unsigned)g_run_id);
        return;
    }
    if (C0 == "START" && g_profile == Profile::SENSORS) { out.println("ERR profile SENSORS: motors disabled (LOAD FINAL to drive)"); return; }
    if (C0 == "START") {
        char* a = arg(); bool force = a && String(a).equalsIgnoreCase("FORCE");
        if (g_mode == Mode::IDLE || g_mode == Mode::CALIB) { out.println("ERR choose MODE NN|PID|LF|MANUAL first"); return; }
        if (!batteryOk() && !force) { out.printf("ERR battery %.2f V < %.1f V: charge it (START FORCE overrides)\n", (float)g_battery, BATTERY_LOW_V); return; }
        if (W.fault) { portENTER_CRITICAL(&mux); W.fault = 0; portEXIT_CRITICAL(&mux); }
        g_manual_l = g_manual_r = 0;
        g_run_id = g_run_id + 1;
        prefs.begin("robot", false); prefs.putUInt("runid", g_run_id); prefs.end();
        g_start_req = true; g_run = true;
        out.printf("OK running %s (run %u, logged to flash: LOG GET)\n", modeName(g_mode), (unsigned)g_run_id); return;
    }
    if (C0 == "M") {
        char* a = arg(); char* b = arg();
        if (!a || !b) { out.println("ERR M <v_l> <v_r>"); return; }
        float lim = P.max_speed, ml, mr;
        if (!num(a, ml) || !num(b, mr)) { out.println("ERR M <v_l> <v_r>: not numbers"); return; }
        g_manual_l = fw::clampv(ml, -lim, lim); g_manual_r = fw::clampv(mr, -lim, lim);
        out.println("OK"); return;
    }
    if (C0 == "GET") {
        char* a = arg();
        for (int i = 0; i < N_PARAMS; ++i)
            if (!a || !strcmp(a, PARAM_DEFS[i].name))
                out.printf("%s %.6g  (default %.6g, %s) %s\n", PARAM_DEFS[i].name, P.*(PARAM_DEFS[i].field), PARAM_DEFS[i].def,
                           PARAM_DEFS[i].group, PARAM_DEFS[i].help);
        return;
    }
    if (C0 == "SET") {
        char* n = arg(); char* v = arg();
        int i = n ? ParamFind(n) : -1;
        if (i < 0 || !v) { out.println("ERR SET <name> <value> (GET lists names)"); return; }
        float xv;
        if (!num(v, xv) || strtok_r(nullptr, " \t", &save)) { out.printf("ERR SET %s: '%s' is not a single number\n", n, v); return; }
        float x = fw::clampv(xv, PARAM_DEFS[i].lo, PARAM_DEFS[i].hi);
        P.*(PARAM_DEFS[i].field) = x; g_params_dirty = true;
        out.printf("OK %s = %.6g (not saved; SAVE to keep)\n", n, x); return;
    }
    if (C0 == "SAVE") { saveParams(); out.println("OK saved to NVS"); return; }
    if (C0 == "LOAD") {
        char* a = arg();
        if (!a) { loadParams(); g_params_dirty = true; out.println("OK parameters reloaded from NVS"); return; }
        String s = String(a); s.toUpperCase();
        if (s != "FINAL" && s != "SENSORS") { out.println("ERR LOAD FINAL | LOAD SENSORS | LOAD (= reload parameters)"); return; }
        stopAll(nullptr);
        g_profile = s == "SENSORS" ? Profile::SENSORS : Profile::FINAL;
        prefs.begin("robot", false); prefs.putInt("profile", (int)g_profile); prefs.end();
        if (g_profile == Profile::SENSORS)
            out.printf("OK profile SENSORS: motors disabled; live R lines while connected, flash log (%lu records) while not\n%s\n",
                       (unsigned long)g_slog.count(), (String("RH,") + SENS_HEADER).c_str());
        else out.println("OK profile FINAL (driving)");
        return;
    }
    if (C0 == "PROFILE") { out.printf("profile %s\n", g_profile == Profile::SENSORS ? "SENSORS" : "FINAL"); return; }
    if (C0 == "REACT") {  // REACT [v m/s] [threshold mm]: reaction-time test (see firmware/README.md)
        if (g_profile != Profile::FINAL) { out.println("ERR REACT needs LOAD FINAL"); return; }
        if (g_mode != Mode::NN && g_mode != Mode::PID && g_mode != Mode::LINEFIT) { out.println("ERR choose MODE NN|PID|LF first"); return; }
        float v = 0.06f, thr = 15;
        char* a = arg(); if (a && !num(a, v)) { out.println("ERR REACT [v_mps] [threshold_mm]"); return; }
        a = arg(); if (a && !num(a, thr)) { out.println("ERR REACT [v_mps] [threshold_mm]"); return; }
        g_react = ReactState();
        g_react.v = fw::clampv(v, 0.02f, 0.15f); g_react.thr_m = fw::clampv(thr, 3.0f, 100.0f) / 1000.0f;
        g_react.t_start_us = (uint32_t)esp_timer_get_time();
        g_run_id = g_run_id + 1;
        g_start_req = true; g_run = true; g_react.phase = 1;
        out.printf("OK REACT: straight at %.2f m/s until |L-R| changes by %.0f mm, then %s; result follows\n", g_react.v, thr, modeName(g_mode));
        return;
    }
    if (C0 == "LOG") {
        char* a = arg(); String s = a ? String(a) : String("STATUS"); s.toUpperCase();
        char* a2 = arg(); String which = a2 ? String(a2) : String(g_profile == Profile::FINAL ? "RUN" : "SENS"); which.toUpperCase();
        if (which == "RUN") {  // FINAL profile: the run log (every control tick of every run, flash)
            if (s == "CLEAR") { out.println(g_rlog.clear() ? "OK run log cleared" : "ERR flash log not available"); return; }
            if (s == "GET" && &out == (Print*)&g_tcpOut) { out.println("ERR logs over USB only (get_log.bat)"); return; }
            if (s == "GET") { startRunGet(&out == (Print*)&g_tcpOut); out.printf("OK sending %lu run records\n", (unsigned long)g_rlog.count()); return; }
            out.printf("run log: %s, %lu records (ring of %lu, ~%.1f min at 26 Hz), last run %u, %lu dropped in RAM\n",
                       g_rlog.ok() ? "flash OK" : "NO FLASH", (unsigned long)g_rlog.count(), (unsigned long)RunLog::CAPACITY,
                       RunLog::CAPACITY / 26.0f / 60.0f, (unsigned)g_run_id, (unsigned long)g_run_dropped);
            if (s != "SUMMARY" && s != "STATUS") out.println("(LOG GET|CLEAR|STATUS [RUN|SENS]; default = the current profile's log)");
            return;
        }
        if (s == "CLEAR") { out.println(g_slog.clear() ? "OK sensor log cleared" : "ERR flash log not available"); return; }
        if (s == "SUMMARY") { g_slog.summary(out, TOF_TIMING_BUDGET_US / 1000.0f); return; }
        if (s == "GET" && &out == (Print*)&g_tcpOut) { out.println("ERR logs over USB only (get_log.bat)"); return; }
        if (s == "GET") { startLogGet(&out == (Print*)&g_tcpOut); out.printf("OK sending %lu records\n", (unsigned long)g_slog.count()); return; }
        out.printf("sensor log: %s, %lu records (ring of %lu), %lu dropped in RAM\n", g_slog.ok() ? "flash OK" : "NO FLASH",
                   (unsigned long)g_slog.count(), (unsigned long)SensLog::CAPACITY, (unsigned long)g_rec_dropped);
        return;
    }
    if (C0 == "DEFAULTS") { if (g_run) stopAll("defaults"); resetDefaults(); out.println("OK compiled-in defaults restored, NVS cleared"); return; }
    if (C0 == "PARAMS") {
        out.print("[");
        for (int i = 0; i < N_PARAMS; ++i)
            out.printf("%s{\"n\":\"%s\",\"v\":%.6g,\"d\":%.6g,\"lo\":%.6g,\"hi\":%.6g,\"g\":\"%s\",\"h\":\"%s\"}", i ? "," : "",
                       PARAM_DEFS[i].name, P.*(PARAM_DEFS[i].field), PARAM_DEFS[i].def, PARAM_DEFS[i].lo, PARAM_DEFS[i].hi,
                       PARAM_DEFS[i].group, PARAM_DEFS[i].help);
        out.println("]"); return;
    }
    if (C0 == "NNW") { parseNnWeights(line.c_str() + 3, out); return; }
    if (C0 == "NNGET") { for (int i = 0; i < 66; ++i) out.printf("%.6g%c", g_nn_flat[i], i == 65 ? '\n' : ' '); return; }
    if (C0 == "TEL") {
        char* a = arg(); bool on = a && String(a).equalsIgnoreCase("ON");
        if (tel_flag) { *tel_flag = on; if (on) out.println(TEL_HEADER); out.printf("OK telemetry %s\n", on ? "on" : "off"); }
        else out.println("ERR this link has no telemetry stream (use /tel)");
        return;
    }
    if (C0 == "TELHDR") { out.println(TEL_HEADER); return; }
    if (C0 == "CAL") {
        char* a = arg(); if (!a) { out.println(HELP_TEXT); return; }
        String s = String(a); s.toUpperCase();
        char* b = arg(); char* c2 = arg();
        bool ff_rev = false;
        if (s == "FF" && b && String(b).equalsIgnoreCase("REV")) { ff_rev = true; b = nullptr; }
        float x = 0, x2 = 0;
        if ((b && !num(b, x)) || (c2 && !num(c2, x2)) || strtok_r(nullptr, " \t", &save)) {
            out.printf("ERR CAL %s: bad arguments (numbers only, at most two) - two commands on one line?\n", s.c_str()); return;
        }
        if (s == "STOP") { stopAll("CAL STOP"); while (g_cal_req) delay(1); g_cal_req_state = CalState(); g_cal_req = true; out.println("OK"); return; }
        if (s == "END") {  // finishes TICKS
            if (C.type == Cal::TICKS) {
                int64_t c[2]; readCounts(c[0], c[1]);
                long long l = c[0] - C.c0[0], r = c[1] - C.c0[1];
                out.printf("CAL TICKS result: left %lld right %lld per revolution\n", l, r);
                CalState s2; s2.type = Cal::NONE; s2.has_sugg = true; s2.n_sugg = 1; strcpy(s2.sugg_name[0], "ticks_rev");
                s2.sugg_val[0] = 0.5f * (fabsf((float)l) + fabsf((float)r));
                out.printf("CAL suggestion: SET ticks_rev %.1f  (then CAL APPLY or SET it yourself, and SAVE)\n", s2.sugg_val[0]);
                while (g_cal_req) delay(1);
                g_cal_req_state = s2; g_cal_req = true; g_run = false;
            } else out.println("ERR no CAL TICKS running");
            return;
        }
        if (s == "APPLY") {
            if (!C.has_sugg) { out.println("ERR no calibration result to apply"); return; }
            for (int i = 0; i < C.n_sugg; ++i) {
                int k = ParamFind(C.sugg_name[i]);
                if (k >= 0) { P.*(PARAM_DEFS[k].field) = C.sugg_val[i]; out.printf("OK %s = %.6g\n", C.sugg_name[i], C.sugg_val[i]); }
            }
            C.has_sugg = false; C.n_sugg = 0; g_params_dirty = true;
            out.println("Applied (not saved; SAVE to keep)"); return;
        }
        if (s == "DIST") {  // after CAL DRIVE: real distance D and rotation (deg, + = left)
            if (!C.dticks[0] && !C.dticks[1]) { out.println("ERR run CAL DRIVE first"); return; }
            float D = x, rot = x2 * fw::PI_F / 180.0f;
            float real_l = D - rot * P.track_w / 2, real_r = D + rot * P.track_w / 2;
            float enc_l = C.dticks[0] * mPerTick(0), enc_r = C.dticks[1] * mPerTick(1);
            C.n_sugg = 0;
            addSugg("wscale_l", P.wscale_l * real_l / enc_l);
            addSugg("wscale_r", P.wscale_r * real_r / enc_r);
            out.printf("CAL DIST: ticks per metre L %.1f R %.1f; suggestions wscale_l %.4f wscale_r %.4f (CAL APPLY, SAVE)\n",
                       C.dticks[0] / real_l, C.dticks[1] / real_r, C.sugg_val[0], C.sugg_val[1]);
            return;
        }
        if (s == "TURNS") {  // after CAL SPIN: real number of turns
            if (C.enc_rot <= 0 || x <= 0) { out.println("ERR run CAL SPIN first, then CAL TURNS <real_turns>"); return; }
            float n_enc = C.enc_rot / (2 * fw::PI_F);
            if (!C.trusted) out.println("WARNING: the last CAL SPIN was asymmetric or saturated; this track width is UNTRUSTED.");
            C.n_sugg = 0; addSugg("track_w", P.track_w * n_enc / x);
            out.printf("CAL TURNS: effective track width %.4f m (was %.4f). CAL APPLY, SAVE.\n", C.sugg_val[0], P.track_w);
            return;
        }
        Cal t = Cal::NONE; float a1 = x;
        if (s == "TICKS") t = Cal::TICKS;
        else if (s == "DIR") t = Cal::DIR;
        else if (s == "DRIVE") { t = Cal::DRIVE; if (a1 <= 0) a1 = 1.0f; }
        else if (s == "SPIN") { t = Cal::SPIN; if (a1 <= 0) a1 = 5; }
        else if (s == "MAXSPEED") t = Cal::MAXSPEED;
        else if (s == "FF") t = Cal::FF;
        else if (s == "STEP") { t = Cal::STEP; if (a1 <= 0) a1 = P.cal_step; }
        else if (s == "AUTOTUNE") { t = Cal::AUTOTUNE; if (a1 <= 0) a1 = P.cal_step; }
        else if (s == "TOF") { t = Cal::TOF; }
        if (t == Cal::NONE) { out.println("ERR unknown CAL"); return; }
        // Speeds the wheel PID can actually reach (with headroom): DRIVE / SPIN / STEP above ~70 % of max_speed run
        // at the PWM clamp, i.e. open loop (the cause of the asymmetric CAL SPIN and the flat CAL AUTOTUNE).
        if (t == Cal::STEP || t == Cal::AUTOTUNE) {
            float lim = 0.7f * P.max_speed;
            if (a1 > lim) { out.printf("NOTE step target %.3f m/s > 70 %% of max_speed %.3f: using %.3f\n", a1, P.max_speed, lim); a1 = lim; }
        }
        if ((t == Cal::DRIVE && P.cal_speed > 0.7f * P.max_speed) || (t == Cal::SPIN && P.cal_turn > 0.7f * P.max_speed))
            out.printf("WARNING cal_speed / cal_turn above 70 %% of max_speed (%.3f m/s): the wheels will saturate\n", P.max_speed);
        if (g_profile == Profile::SENSORS && t != Cal::TICKS && t != Cal::TOF) { out.println("ERR profile SENSORS: motors disabled"); return; }
        if (t != Cal::TICKS && t != Cal::TOF && t != Cal::DIR && !batteryOk()) { out.printf("ERR battery %.2f V too low\n", (float)g_battery); return; }
        float a2 = 0;
        g_cal_ff_rev = ff_rev;
        if (t == Cal::TOF) { a2 = x; a1 = x2; }  // CAL TOF [n] [true_mm]
        if (startCal(t, a1, a2, out)) {
            out.printf("OK CAL %s started\n", s.c_str());
        }
        return;
    }
    if (C0 == "WIFI") {
        char* a = arg(); if (!a) { out.println("ERR WIFI AP | WIFI STA <ssid> <pass>"); return; }
        String s = String(a); s.toUpperCase();
        if (s == "ON" || s == "OFF") {
            prefs.begin("robot", false); prefs.putUInt("wifi_on", s == "ON" ? 1 : 0); prefs.end();
            out.printf("OK WiFi %s after REBOOT\n", s == "ON" ? "ON" : "OFF (USB serial only)"); return;
        }
        if (!g_wifi_on) { out.println("WiFi is OFF (WIFI ON + REBOOT turns it on). Other WIFI settings are kept for then."); if (s == "STATUS" || s == "SCAN") return; }
        if (s == "STATUS") {
            out.printf("WiFi: target %s (2nd: %s), %s%s%s, ip %s, last disconnect reason %u (%s)\n", g_wifi_ss.length() ? g_wifi_ss.c_str() : "(own access point only)",
                       g_wifi_ss2.length() ? g_wifi_ss2.c_str() : "none", WiFi.status() == WL_CONNECTED ? "CONNECTED to " : "not connected",
                       WiFi.status() == WL_CONNECTED ? WiFi.SSID().c_str() : "", "", g_ip.c_str(), (unsigned)g_wifi_reason,
                       wifiReasonText(g_wifi_reason));
            return;
        }
        if (s == "SCAN") {  // blocks ~2-4 s
            if (!(WiFi.getMode() & WIFI_STA)) WiFi.mode(WIFI_AP_STA);
            int n = WiFi.scanNetworks();
            out.printf("WiFi scan: %d networks (2.4 GHz only - the ESP32 cannot see 5 GHz)\n", n);
            for (int i = 0; i < n; ++i)
                out.printf("  %-24s ch %2d  %4d dBm%s\n", WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i),
                           WiFi.SSID(i) == g_wifi_ss ? "   <- the one it tries to join" : "");
            if (g_wifi_ss.length()) {
                bool seen = false;
                for (int i = 0; i < n; ++i) if (WiFi.SSID(i) == g_wifi_ss) seen = true;
                if (!seen) out.printf("'%s' is NOT visible: hotspot off, on 5 GHz, or another name. Windows: Mobile hotspot -> Edit -> Band 2.4 GHz.\n", g_wifi_ss.c_str());
            }
            WiFi.scanDelete();
            return;
        }
        prefs.begin("robot", false);
        if (s == "AP") { P.wifi_sta = 0; prefs.putFloat("wifi_sta", 0); out.println("OK access point after REBOOT"); }
        else if (s == "STA") {
            char* ss = arg(); char* pw = arg();
            if (!ss) { out.println("ERR WIFI STA <ssid> <pass>"); prefs.end(); return; }
            prefs.putString("ssid", ss); prefs.putString("pass", pw ? pw : "");
            P.wifi_sta = 1; prefs.putFloat("wifi_sta", 1);
            out.println("OK station mode after REBOOT (falls back to the access point if it cannot connect)");
        }
        else if (s == "ALT") {  // second network, tried when the first is not found within 5 s
            char* ss = arg(); char* pw = arg();
            if (!ss) { out.println("ERR WIFI ALT <ssid> <pass> | WIFI ALT OFF"); prefs.end(); return; }
            String o = String(ss); o.toUpperCase();
            if (o == "OFF") { prefs.remove("ssid2"); prefs.remove("pass2"); g_wifi_ss2 = ""; g_wifi_pw2 = ""; out.println("OK 2nd network removed"); }
            else { prefs.putString("ssid2", ss); prefs.putString("pass2", pw ? pw : ""); g_wifi_ss2 = ss; g_wifi_pw2 = pw ? pw : "";
                   out.printf("OK 2nd network '%s' saved: tried when '%s' is not there for 5 s (now: REBOOT)\n", ss, g_wifi_ss.c_str()); }
        }
        prefs.end(); return;
    }
    if (C0 == "REBOOT") { stopAll("reboot"); out.println("OK rebooting"); delay(200); ESP.restart(); return; }
    out.println("ERR unknown command (HELP)");
}


// ============================================================================================ web
static String jsonEscape(const String& in) {
    String o; o.reserve(in.length() + 8);
    for (size_t i = 0; i < in.length(); ++i) { char c = in[i]; if (c == '"' || c == '\\') o += '\\'; if (c == '\n') { o += "\\n"; continue; } if ((uint8_t)c >= 32) o += c; }
    return o;
}
// JSON of /tel and /log (HTTP) and of the same requests over Bluetooth (bleWeb).
static String telJson() {
    return "{\"tel\":\"" + jsonEscape(g_last_tel) + "\",\"hdr\":\"" + String(TEL_HEADER) + "\",\"mode\":\"" + modeName(g_mode) +
                   "\",\"profile\":\"" + String(g_profile == Profile::SENSORS ? "SENSORS" : "FINAL") +
                   "\",\"slog\":" + String((unsigned long)g_slog.count()) +
                   ",\"fw\":\"" __DATE__ " " __TIME__ "\",\"rst\":\"" + String(g_reset_why) + "\",\"up_s\":" + String((unsigned long)(millis() / 1000)) + ",\"runid\":" + String((unsigned)g_run_id) + ",\"run\":" + String((int)g_run) + ",\"bat\":" + String((float)g_battery, 2) + ",\"logseq\":" + String(g_log_seq) +
                   ",\"period_us\":" + String((unsigned long)g_ctrl_period_us) + ",\"overruns\":" + String((unsigned long)g_ctrl_overruns) + "}";
}
static String logJson(uint32_t since) {
    String j = "{\"seq\":" + String(g_log_seq) + ",\"lines\":[";
    uint32_t first = g_log_seq > LOGN ? g_log_seq - LOGN : 0;
    bool comma = false;
    for (uint32_t s = (since > first ? since : first); s < g_log_seq; ++s) {
        j += (comma ? ",\"" : "\"") + jsonEscape(g_log[s % LOGN]) + "\""; comma = true;
    }
    return j + "]}";
}
// Map ticks newer than since, at most max_ticks of them (Bluetooth: small answers; HTTP /map streams them all).
static String mapJson(uint32_t since, uint32_t max_ticks) {
    uint32_t seq;
    portENTER_CRITICAL(&mux); seq = g_map_seq; portEXIT_CRITICAL(&mux);
    if (since > seq) since = 0;
    if (seq - since > (uint32_t)MAPN - 8) since = seq - (MAPN - 8);
    if (seq - since > max_ticks) since = seq - max_ticks;  // fell behind: the newest ones (the page just continues)
    char g[200];
    snprintf(g, sizeof g, "[[%.5f,%.5f,%.2f],[%.5f,%.5f,%.2f],[%.5f,%.5f,%.2f],%.4f,%.4f,%.4f]",
             TOF_POSE_RIGHT, TOF_POSE_FRONT, TOF_POSE_LEFT, BODY_FRONT_M, BODY_REAR_M, BODY_WIDTH_M);
    String j = String("{\"next\":") + String((unsigned long)seq) + ",\"max\":" + String(P.tof_max, 3) + ",\"geo\":" + g + ",\"t\":[";
    char b[112]; bool first = true;
    for (uint32_t i = since; i < seq && g_map_buf; ++i) {
        MapTick t;
        portENTER_CRITICAL(&mux); t = g_map_buf[i % MAPN]; portEXIT_CRITICAL(&mux);
        if (t.seq != i) continue;
        snprintf(b, sizeof b, "%s[%lu,%u,%u,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", first ? "" : ",", (unsigned long)t.seq,
                 (unsigned)t.run, (unsigned)t.ok, t.x, t.y, t.th, t.mm[0] / 1000.0f, t.mm[1] / 1000.0f, t.mm[2] / 1000.0f);
        j += b; first = false;
    }
    return j + "]}";
}
#if USE_BLE
// The tuning page over Bluetooth (webpage.h, opened from a secure page: see firmware/newest_firmware/README.md).
// Request: WEB <id> TEL | PARAMS | LOG <since> | MAP <since> | CMD <command line> | NNW <model text on one line>
// Answer:  "@<id>{" line, the body (the same text / JSON as the HTTP endpoint), "@<id>}" line.
static void bleWeb(const String& line) {
    char what[12] = {0}; unsigned id = 0; int off = 0;
    if (sscanf(line.c_str(), "WEB %u %11s %n", &id, what, &off) < 2) { g_bleOut.println("ERR WEB <id> TEL|PARAMS|LOG|MAP|CMD|NNW ..."); return; }
    const char* rest = off > 0 ? line.c_str() + off : "";
    StrPrint sp;
    String w = String(what); w.toUpperCase();
    if (w == "TEL") sp.s = telJson();
    else if (w == "PARAMS") handleCommand("PARAMS", sp, nullptr);
    else if (w == "LOG") sp.s = logJson((uint32_t)strtoul(rest, nullptr, 10));
    else if (w == "MAP") sp.s = mapJson((uint32_t)strtoul(rest, nullptr, 10), 40);
    else if (w == "CMD") handleCommand(String(rest), sp, nullptr);
    else if (w == "NNW") parseNnWeights(rest, sp);
    else sp.s = "ERR unknown WEB request";
    g_bleOut.printf("@%u{\n", id);
    g_bleOut.print(sp.s);
    if (sp.s.length() && sp.s[sp.s.length() - 1] != '\n') g_bleOut.print("\n");
    g_bleOut.printf("@%u}\n", id);
}
#endif
static void setupWeb() {
    web.on("/", HTTP_GET, []() { web.send(200, "text/html", WEB_PAGE); });
    web.on("/cmd", HTTP_ANY, []() {
        StrPrint sp; String c = web.hasArg("c") ? web.arg("c") : web.arg("plain");
        handleCommand(c, sp, nullptr);
        web.send(200, "text/plain", sp.s);
    });
    web.on("/params", HTTP_GET, []() { StrPrint sp; handleCommand("PARAMS", sp, nullptr); web.send(200, "application/json", sp.s); });
    web.on("/tel", HTTP_GET, []() { web.send(200, "application/json", telJson()); });
    web.on("/log", HTTP_GET, []() { web.send(200, "application/json", logJson(web.hasArg("since") ? web.arg("since").toInt() : 0)); });
    // Live map: ticks newer than ?since=<seq>, as [seq,run,ok,x,y,th,rR,rF,rL] (m, rad). "next" = the since for the next
    // poll; if the page fell more than MAPN ticks behind, the oldest ones are gone (it just continues).
    web.on("/map", HTTP_GET, []() {
        uint32_t since = web.hasArg("since") ? (uint32_t)strtoul(web.arg("since").c_str(), nullptr, 10) : 0;
        uint32_t seq;
        portENTER_CRITICAL(&mux); seq = g_map_seq; portEXIT_CRITICAL(&mux);
        if (since > seq) since = 0;                               // the robot rebooted: start over
        if (seq - since > (uint32_t)MAPN - 8) since = seq - (MAPN - 8);  // keep clear of the entries being overwritten
        web.setContentLength(CONTENT_LENGTH_UNKNOWN);
        char g[200];  // geometry for drawing (robot frame, m / deg): sensor poses R, F, L, then body front, rear, width
        snprintf(g, sizeof g, "[[%.5f,%.5f,%.2f],[%.5f,%.5f,%.2f],[%.5f,%.5f,%.2f],%.4f,%.4f,%.4f]",
                 TOF_POSE_RIGHT, TOF_POSE_FRONT, TOF_POSE_LEFT, BODY_FRONT_M, BODY_REAR_M, BODY_WIDTH_M);
        web.send(200, "application/json", String("{\"next\":") + String((unsigned long)seq) + ",\"max\":" + String(P.tof_max, 3) +
                 ",\"geo\":" + g + ",\"t\":[");
        String chunk; char b[112]; bool first = true;
        for (uint32_t i = since; i < seq; ++i) {
            MapTick t;
            if (!g_map_buf) break;
            portENTER_CRITICAL(&mux); t = g_map_buf[i % MAPN]; portEXIT_CRITICAL(&mux);
            if (t.seq != i) continue;                             // overwritten meanwhile: skip it
            snprintf(b, sizeof b, "%s[%lu,%u,%u,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", first ? "" : ",", (unsigned long)t.seq,
                     (unsigned)t.run, (unsigned)t.ok, t.x, t.y, t.th, t.mm[0] / 1000.0f, t.mm[1] / 1000.0f, t.mm[2] / 1000.0f);
            chunk += b; first = false;
            if (chunk.length() > 1500) { web.sendContent(chunk); chunk = ""; }
        }
        chunk += "]}";
        web.sendContent(chunk);
    });
    // The FINAL run log as CSV. /runlog.csv = everything in flash; /runlog.csv?run=N = only run (log segment) N, with
    // readable controller columns added; ?run=last = the newest segment that has records. Download file name:
    // robot_run<N>_<mode>.csv. Streams in chunks; blocks loop() meanwhile (control, wheels and STOP on port 81 go on).
    // Log downloads are USB only (get_log.bat / robot_link.py LOG GET): no /runlog.csv, /senslog.csv over WiFi.
    web.on("/nnw", HTTP_POST, []() { StrPrint sp; parseNnWeights(web.arg("plain").c_str(), sp); web.send(200, "text/plain", sp.s); });
    web.begin();
    tcpServer.begin();
    stopServer.begin(); stopServer.setNoDelay(true);
}
static void setupWifi() {
    // Default network (config.h, e.g. the PC hotspot "A"): set once on the first boot of this firmware, so a robot
    // that was in access-point mode before joins the hotspot now. WIFI STA / WIFI AP change it afterwards.
    prefs.begin("robot", false);
    if (prefs.getUInt("wifi_v", 0) < 2) {
        prefs.putString("ssid", WIFI_DEFAULT_SSID); prefs.putString("pass", WIFI_DEFAULT_PASS);
        prefs.putFloat("wifi_sta", 1); prefs.putUInt("wifi_v", 2); P.wifi_sta = 1;
    }
    String ss = prefs.getString("ssid", WIFI_DEFAULT_SSID), pw = prefs.getString("pass", WIFI_DEFAULT_PASS);
    g_wifi_ss2 = prefs.getString("ssid2", ""); g_wifi_pw2 = prefs.getString("pass2", "");
    if (g_wifi_ss2.length()) {  // the WIFI ALT network (home WiFi) is tried FIRST, the hotspot (WIFI STA, "A") second
        String t = ss; ss = g_wifi_ss2; g_wifi_ss2 = t;
        t = pw; pw = g_wifi_pw2; g_wifi_pw2 = t;
    }
    // The WiFi mode is read here directly: loadParams() ignores ALL saved values while the parameter format is
    // older than this build, which reset wifi_sta to "own access point" on every boot after the first one (the
    // robot joined the hotspot once, then never again). Only WIFI AP / WIFI STA change it.
    P.wifi_sta = prefs.getFloat("wifi_sta", 1.0f);
    prefs.end();
    bool sta_ok = false;
    g_wifi_ss = (P.wifi_sta > 0.5f) ? ss : String(""); g_wifi_pw = pw;
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) { g_wifi_reason = info.wifi_sta_disconnected.reason; },
                 ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    if (P.wifi_sta > 0.5f && ss.length()) {
        WiFi.mode(WIFI_STA); WiFi.begin(ss.c_str(), pw.c_str());
        int wait = g_wifi_ss2.length() ? 50 : 100;  // 5 s when there is a 2nd network to try, else 10 s
        for (int i = 0; i < wait && WiFi.status() != WL_CONNECTED; ++i) delay(100);
        if (WiFi.status() != WL_CONNECTED && g_wifi_ss2.length()) {
            Serial.printf("WiFi: %s not there after 5 s, trying %s\n", ss.c_str(), g_wifi_ss2.c_str());
            // Give the first attempt time to wind down before asking the second router: switching within ~100 ms
            // made a home router refuse ("Association refused too many times"). One more try if it refuses.
            for (int attempt = 0; attempt < 2 && WiFi.status() != WL_CONNECTED; ++attempt) {
                WiFi.disconnect(false); delay(attempt ? 1500 : 800);
                WiFi.begin(g_wifi_ss2.c_str(), g_wifi_pw2.c_str());
                for (int i = 0; i < 80 && WiFi.status() != WL_CONNECTED; ++i) delay(100);  // up to 8 s
            }
            if (WiFi.status() == WL_CONNECTED) ss = g_wifi_ss2;
        }
        sta_ok = WiFi.status() == WL_CONNECTED;
        if (sta_ok) g_ip = WiFi.localIP().toString();
    }
    if (!sta_ok) {
        uint8_t mac[6]; WiFi.macAddress(mac);
        char ap[32]; snprintf(ap, sizeof ap, "STR-Robot-%02X%02X", mac[4], mac[5]);
        if (P.wifi_sta > 0.5f && ss.length()) {
            // Hotspot not there (yet): own access point AND keep trying to join it (loop() reports when it does).
            WiFi.mode(WIFI_AP_STA); WiFi.softAP(ap, "robot1234"); WiFi.begin(ss.c_str(), pw.c_str());
            Serial.printf("WiFi: %s%s%s not joined yet, still trying (every 15 s). Meanwhile access point %s (password robot1234), http://%s\n",
                          ss.c_str(), g_wifi_ss2.length() ? " / " : "", g_wifi_ss2.c_str(), ap, WiFi.softAPIP().toString().c_str());
        } else {
            WiFi.mode(WIFI_AP); WiFi.softAP(ap, "robot1234");
            Serial.printf("WiFi access point %s, password robot1234, http://%s\n", ap, WiFi.softAPIP().toString().c_str());
        }
        g_ip = "AP " + WiFi.softAPIP().toString();
    } else Serial.printf("WiFi connected to %s, http://%s  (or http://robot.local)\n", ss.c_str(), g_ip.c_str());
    WiFi.setSleep(false);  // lower latency for the TCP/HTTP link
    if (MDNS.begin("robot")) MDNS.addService("http", "tcp", 80);  // http://robot.local (PCs with mDNS / Bonjour)
}
// Called once a second: notices when the robot joins (or loses) the hotspot after boot and says where it is.
static void checkWifi() {
    static bool was = false;
    bool now = WiFi.status() == WL_CONNECTED;
    if (now && !was) {
        g_ip = WiFi.localIP().toString();
        msg("WiFi joined %s: http://%s (or http://robot.local)", WiFi.SSID().c_str(), g_ip.c_str());
    } else if (!now && was) {
        msg("WiFi: hotspot lost (%s), reconnecting", wifiReasonText(g_wifi_reason));
        g_ip = (WiFi.getMode() & WIFI_AP) ? "AP " + WiFi.softAPIP().toString() : String("-");
    }
    was = now;
    // Not joined: try again every 15 s, and say why the last attempt failed (web page log, serial, WIFI STATUS).
    static uint32_t last_try = millis();
    if (!now && g_wifi_ss.length() && millis() - last_try > 15000) {
        last_try = millis();
        msg("WiFi: not joined to %s%s%s yet (last reason: %s); trying again. WIFI SCAN lists what the robot sees.",
            g_wifi_ss.c_str(), g_wifi_ss2.length() ? " / " : "", g_wifi_ss2.c_str(), wifiReasonText(g_wifi_reason));
        if (!(WiFi.getMode() & WIFI_STA)) WiFi.mode(WIFI_AP_STA);
        WiFi.disconnect(false);
        static bool second = false;  // with a 2nd network: alternate between the two at every attempt
        second = g_wifi_ss2.length() ? !second : false;
        if (second) WiFi.begin(g_wifi_ss2.c_str(), g_wifi_pw2.c_str());
        else WiFi.begin(g_wifi_ss.c_str(), g_wifi_pw.c_str());
    }
}

// ============================================================================================ setup / loop
void setup() {
    // Motors off before anything else (boot safety).
    pinMode(PIN_MOTOR_RIGHT_DIR, OUTPUT); pinMode(PIN_MOTOR_RIGHT_PWM, OUTPUT);
    pinMode(PIN_MOTOR_LEFT_DIR, OUTPUT); pinMode(PIN_MOTOR_LEFT_PWM, OUTPUT);
    setMotors(0, 0);
    pinMode(PIN_LED_LOWBAT, OUTPUT); digitalWrite(PIN_LED_LOWBAT, LOW);
    // A real TX buffer: without it availableForWrite() reports only the 128-byte UART FIFO, and LOG GET over USB
    // (which waits for >= 380 free bytes per row) never sent a single row.
    Serial.setTxBufferSize(4096);
    Serial.begin(115200);
    delay(50);
    Serial.println("\nrobot_fw starting (motors stopped)");

    g_msgQ = xQueueCreate(24, sizeof(Line));
    g_recQ = xQueueCreate(128, sizeof(SensRec));
    g_runQ = xQueueCreate(256, sizeof(RunRec));  // ~10 s of ticks: a log download during a run blocks loop()
    if (!g_slog.begin()) Serial.println("WARNING: LittleFS not available: the SENSORS profile cannot store offline logs");
    prefs.begin("robot", true);
    g_profile = prefs.getInt("profile", 0) == 1 ? Profile::SENSORS : Profile::FINAL;
    g_run_id = (uint16_t)prefs.getUInt("runid", 0);
    prefs.end();
    if (!g_rlog.begin(g_run_id)) Serial.println("WARNING: LittleFS not available: runs cannot be logged to flash");
    Serial.printf("Profile %s (LOAD FINAL / LOAD SENSORS to switch)\n", g_profile == Profile::SENSORS ? "SENSORS: motors disabled" : "FINAL");
    g_telQ = xQueueCreate(16, sizeof(Line));
    loadParams();

    ESP32Encoder::useInternalWeakPullResistors = puType::up;  // as in Tom's firmware
    encR.attachFullQuad(PIN_ENC_RIGHT_A, PIN_ENC_RIGHT_B);
    encL.attachFullQuad(PIN_ENC_LEFT_A, PIN_ENC_LEFT_B);
    encR.clearCount(); encL.clearCount();

    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(I2C_CLOCK_HZ);
    oledOK = display.begin(OLED_ADDR, true);
    if (oledOK) { display.clearDisplay(); display.setTextColor(SH110X_WHITE); display.setCursor(0, 0); display.print("robot_fw booting..."); display.display(); }
    else Serial.println("WARNING: SH1106 OLED init failed; continuing without display.");
    initTof();
    g_battery = readBattery();

    g_logic.nn = &g_nn; g_logic.pid = &g_pid; g_logic.lf = &g_lf; g_logic.nnm = &g_map; g_logic.nnlf = &g_nnlf;
    g_nnlf.lf = &g_lf; g_nnlf.SetFlat(NNLF_WEIGHTS);
    g_map.SetFlat(NNMAP_WEIGHTS);
    applyParams(); g_params_dirty = false;

    prefs.begin("robot", true); g_wifi_on = prefs.getUInt("wifi_on", 1) == 1; prefs.end();
    if (g_wifi_on) { setupWifi(); setupWeb(); }
#if USE_BLE
    prefs.begin("robot", true); g_ble_on = prefs.getUInt("ble_on", 1) == 1; prefs.end();
    if (g_ble_on) { g_ble.begin(); Serial.printf("Bluetooth LE: %s (Nordic UART Service)\n", g_ble.name); }
#endif
    else {  // default: no radio at all. Everything goes over the USB cable (get_log.bat, robot_link.py, Serial Monitor).
        WiFi.mode(WIFI_OFF); g_ip = "WiFi off";
        Serial.println("WiFi OFF (USB serial only). WIFI ON + REBOOT turns it on.");
    }

    g_map_buf = (MapTick*)calloc(MAPN, sizeof(MapTick));  // live map (/map); nullptr = map off, nothing else affected
    xTaskCreatePinnedToCore(wheelTask, "wheel", 4096, nullptr, 4, nullptr, 1);
    xTaskCreatePinnedToCore(controlTask, "control", 12288, nullptr, 3, nullptr, 1);
    xTaskCreatePinnedToCore(stopTask, "stop", 4096, nullptr, 2, nullptr, 0);
    g_reset_why = resetReasonText();
    msg("robot started: %s", g_reset_why);
    Serial.println("Ready. Motors STOPPED. Send HELP.");
}

static void logLine(const char* s) {
    g_log[g_log_seq % LOGN] = s; g_log_seq++;
    Serial.println(s);
    tcpQueueLine(s, false);
#if USE_BLE
    if (g_ble_on) g_ble.queueLine(s, false);
#endif
}

static void serviceStopPort() {
    while (stopServer.hasClient()) {
        WiFiClient n = stopServer.accept();
        int k = -1;
        for (int i = 0; i < 4 && k < 0; ++i) if (!stopCli[i] || !stopCli[i].connected()) k = i;
        if (k < 0) { k = 0; for (int i = 1; i < 4; ++i) if (stopCliT[i] < stopCliT[k]) k = i; stopCli[k].stop(); }
        stopCli[k] = n; stopCli[k].setNoDelay(true); stopCliT[k] = millis();
    }
    for (int i = 0; i < 4; ++i) {
        if (!stopCli[i]) continue;
        if (stopCli[i].available()) {  // a request arrived: stop first, then answer
            stopAll("STOP (port 81)");
            while (stopCli[i].available()) stopCli[i].read();
            stopCli[i].print("HTTP/1.1 200 OK\r\nAccess-Control-Allow-Origin: *\r\nContent-Type: text/plain\r\n"
                             "Connection: close\r\n\r\nOK STOPPED\n");
            stopCli[i].stop();
        } else if (millis() - stopCliT[i] > 3000) {
            stopCli[i].stop();  // opened but silent: drop it
        }
    }
}
// Runs on core 0, apart from loop() (flash writes, the port-80 web server) and the control / wheel tasks on core 1,
// so nothing on the robot can delay a STOP that reached port 81 by more than ~5 ms.
static void stopTask(void*) {
    for (;;) { if (g_wifi_on) serviceStopPort(); vTaskDelay(pdMS_TO_TICKS(5)); }
}

void loop() {
    // Commands: serial
    static String serLine, tcpLine;
    while (Serial.available()) {
        g_last_serial_rx = millis();
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') { if (serLine.length()) { bool f = g_tel_serial; handleCommand(serLine, Serial, &f); g_tel_serial = f; } serLine = ""; }
        else if (serLine.length() < 1200) serLine += c;
    }
    // Commands: TCP (one client at a time; a new client replaces the old one)
    if (g_wifi_on && tcpServer.hasClient()) {
        WiFiClient n = tcpServer.accept();
        if (tcpClient) tcpClient.stop();
        tcpClient = n; tcpClient.setNoDelay(true); g_tel_tcp = false; g_tx_len = 0;
        tcpQueueLine("robot_fw TCP link. HELP for commands.", false);
    }
    if (tcpClient && tcpClient.connected()) {
        while (tcpClient.available()) {
            char c = (char)tcpClient.read();
            if (c == '\n' || c == '\r') { if (tcpLine.length()) { bool f = g_tel_tcp; handleCommand(tcpLine, g_tcpOut, &f); g_tel_tcp = f; } tcpLine = ""; }
            else if (tcpLine.length() < 1200) tcpLine += c;
        }
    } else if (g_tel_tcp) {
        g_tel_tcp = false;
        if (g_run && g_mode == Mode::MANUAL) stopAll("TCP link closed");
    }
#if USE_BLE
    // Commands: Bluetooth (same protocol; "WEB <id> ..." = a request of the tuning page, see bleWeb)
    if (g_ble_on) {
        static String bleLine; static bool was = false;
        bool now = g_ble.connected();
        if (now != was) {
            was = now; bleLine = "";
            logLine(now ? "LINK bluetooth connected" : "LINK bluetooth disconnected");
            if (!now) { g_tel_ble = false; if (g_run && g_mode == Mode::MANUAL) stopAll("Bluetooth link closed"); }
        }
        for (int c; (c = g_ble.read()) >= 0;) {
            if (c == '\n' || c == '\r') {
                if (bleLine.length()) {
                    if (bleLine.startsWith("WEB ")) bleWeb(bleLine);
                    else { bool f = g_tel_ble; handleCommand(bleLine, g_bleOut, &f); g_tel_ble = f; }
                }
                bleLine = "";
            } else if (bleLine.length() < 1500) bleLine += (char)c;
        }
    }
#endif
    if (g_wifi_on) web.handleClient();

    // Messages and telemetry from the tasks
    Line l;
    while (xQueueReceive(g_msgQ, &l, 0) == pdTRUE) logLine(l.s);
    while (xQueueReceive(g_telQ, &l, 0) == pdTRUE) {
        g_last_tel = l.s;
        // 50 lines/s do not fit through 115200 baud: drop a line rather than block (use TCP for full logs).
        if (g_tel_serial) { if (Serial.availableForWrite() > (int)strlen(l.s) + 2) Serial.println(l.s); else g_tel_dropped++; }
        if (g_tel_tcp) tcpQueueLine(l.s, true);
#if USE_BLE
        if (g_tel_ble) g_ble.queueLine(l.s, true);
#endif
    }
    serviceSensorRecords();
    serviceRunRecords();
    serviceRunGet();
    serviceLogGet();
    tcpFlush();

    // Battery, 1 Hz
    static uint32_t lastBat = 0;
    if (millis() - lastBat > 1000) {
        lastBat = millis();
        g_battery = readBattery();
        if (g_wifi_on) checkWifi();
        digitalWrite(PIN_LED_LOWBAT, g_battery < BATTERY_LOW_V ? HIGH : LOW);
    }
    delay(1);
}
