// params.h - every runtime-tunable value, in one table.
//
// Each entry has a short name (<= 15 chars: it is also the NVS key), a default (from config.h /
// model_defaults.h, i.e. from robot_hardware.txt and the trained model files), a group for the web page,
// and a one-line help. SET/GET work by name over serial, TCP and the web page; SAVE writes NVS; DEFAULTS
// restores the compiled-in values (and erases NVS). Integers are stored as floats and rounded on use.
#pragma once
#include "config.h"
#include "model_defaults.h"

struct Params {
    // --- wheels / drive train
    float ticks_rev, wscale_l, wscale_r, wheel_diam, track_w, max_speed, pwm_limit;
    float w_kp, w_ki, w_kd, ff_static, ff_gain, ff_static_rev, ff_gain_rev, w_period_ms, speed_scale;
    float tof_bias_r, tof_bias_f, tof_bias_l;
    // --- logic shared by all controllers (Robot.hpp)
    float emerg_on, emerg_m, emerg_side_m, emerg_stop_s, emerg_back_v, emerg_turn, emerg_back_m, emerg_rot, emerg_max_s, glitch_m, glitch_hold_s, tof_min, tof_max;
    float steer_on, steer_tau_s, steer_turn_acc, steer_lin_acc, steer_step;
    float link_to_s, model_vmax, nn_in_range, ctrl_min_ms, hand_stop_mm;
    // --- PID controller
    float pid_kp, pid_ki, pid_kd, pid_base, pid_clip, pid_ilim, pid_dalpha, pid_slow;
    // --- LineFit controller
    float lf_kh, lf_kc, lf_window_s, lf_base, lf_maxrange, lf_aim_deg, lf_spread, lf_outlier, lf_acq_turn;
    float lf_parallel, lf_rms, lf_brake, lf_brake_m, lf_window_m, lf_cone_deg, lf_front_m, lf_fstop_m;
    float lfh_kh, lfh_kc, lfh_win_m, lfh_band_m, lfh_search;
    float lf_fallback, lf_fb_qlo, lf_fb_qhi, lf_fb_kp, lf_fb_ki, lf_fb_kd, lf_fb_base;
    // --- calibration
    float cal_speed, cal_turn, cal_step;
    // --- system
    float tel_div, oled_run_ms, wifi_sta;
};

struct ParamDef { const char* name; float Params::*field; float def; float lo, hi; const char* group; const char* help; };

#define PD(n, d, lo, hi, g, h) {#n, &Params::n, (float)(d), (float)(lo), (float)(hi), g, h}
static const ParamDef PARAM_DEFS[] = {
    PD(ticks_rev,   DEF_TICKS_PER_REV, 1, 100000, "wheel", "encoder ticks per wheel revolution (CAL TICKS)"),
    PD(wscale_l,    DEF_WHEEL_SCALE_L, 0.5, 1.5, "wheel", "left wheel distance scale (CAL DRIVE)"),
    PD(wscale_r,    DEF_WHEEL_SCALE_R, 0.5, 1.5, "wheel", "right wheel distance scale (CAL DRIVE)"),
    PD(wheel_diam,  WHEEL_DIAMETER_M, 0.01, 0.2, "wheel", "wheel diameter m"),
    PD(track_w,     DEF_TRACK_W_M, 0.05, 0.3, "wheel", "effective track width m, odometry + scan + LineFit (CAL SPIN)"),
    PD(max_speed,   DEF_MAX_SPEED_MPS, 0.05, 2, "wheel", "measured max wheel speed m/s (CAL MAXSPEED), info + manual clamp"),
    PD(pwm_limit,   DEF_PWM_LIMIT, 0, PWM_MAX, "wheel", "wheel PID output clamp (PWM counts)"),
    PD(w_kp,        DEF_WHEEL_KP, 0, 250, "wheel", "wheel PID Kp, PWM per (tick/period) error"),
    PD(w_ki,        DEF_WHEEL_KI, 0, 10, "wheel", "wheel PID Ki, per PID sample"),
    PD(w_kd,        DEF_WHEEL_KD, 0, 1000, "wheel", "wheel PID Kd, per PID sample (gains: wheel_pid.h ConvertGains)"),
    PD(ff_static,   DEF_WHEEL_FF_STATIC, 0, PWM_MAX, "wheel", "feedforward: PWM to start moving, added in the target's direction"),
    PD(ff_gain,     DEF_WHEEL_FF_GAIN, 0, 250, "wheel", "feedforward: PWM per (tick/period) of target"),
    PD(ff_static_rev, -1, -1, PWM_MAX, "wheel", "reverse feedforward start PWM (CAL FF REV); -1 = same as forward"),
    PD(ff_gain_rev, -1, -1, 250, "wheel", "reverse feedforward PWM per (tick/period) (CAL FF REV); -1 = same as forward"),
    PD(w_period_ms, DEF_WHEEL_PID_PERIOD_MS, 5, 100, "wheel", "wheel PID period ms (changing it needs converted gains)"),
    PD(speed_scale, 1.0, 0, 1.5, "wheel", "multiplies controller wheel targets (use <1 for first runs)"),
    PD(emerg_on,    DEF_EMERG_ON, 0, 1, "logic", "1 = emergency manoeuvre (stop, reverse, steer away; emergency.h, as in the sim)"),
    PD(emerg_m,     DEF_EMERG_FRONT_M, 0.02, 1, "logic", "emergency trigger: front ToF below this m"),
    PD(emerg_side_m, DEF_EMERG_SIDE_M, 0, 0.5, "logic", "emergency trigger: a 45 deg side ToF below this m (0 = off)"),
    PD(emerg_stop_s, DEF_EMERG_STOP_S, 0, 2, "logic", "emergency: stand still this long s"),
    PD(emerg_back_v, DEF_EMERG_BACK_SPEED, 0.01, 0.5, "logic", "emergency: reverse speed m/s"),
    PD(emerg_turn,  DEF_EMERG_TURN_FRAC, 0, 2, "logic", "emergency: wheel speed difference while reversing, x reverse speed"),
    PD(emerg_back_m, DEF_EMERG_BACK_M, 0, 0.5, "logic", "emergency: reverse at most this far m"),
    PD(emerg_rot,   DEF_EMERG_TURN_MAX_RAD, 0, 1.5, "logic", "emergency: rotate at most this much rad while reversing"),
    PD(steer_on,    DEF_STEER_SMOOTH, 0, 1, "logic", "1 = smooth controller outputs (steer_smooth.h, as in the sim)"),
    PD(steer_tau_s, DEF_STEER_TAU_S, 0, 1, "logic", "steering low-pass time constant s"),
    PD(steer_turn_acc, DEF_STEER_TURN_ACCEL, 0.01, 10, "logic", "max change of the turn component m/s per s"),
    PD(steer_lin_acc, DEF_STEER_LIN_ACCEL, 0.01, 10, "logic", "max change of the forward speed m/s per s"),
    PD(steer_step,  DEF_STEER_MAX_STEP, 0, 0.2, "logic", "max change of each wheel target per control tick m/s (0 = off)"),
    PD(emerg_max_s, DEF_EMERG_MAX_S, 0.1, 5, "logic", "emergency: reverse phase time limit s"),
    PD(glitch_m,    DEF_GLITCH_THRESHOLD_M, 0, 4, "logic", "ToF glitch filter threshold m"),
    PD(glitch_hold_s, 0.14, 0, 2, "logic", "ToF glitch filter max hold s: 0.14 = at most 2 readings at the 68 ms tick; a jump lasting 3+ readings is real (turn / opening). Trained with 2.0 (wall gaps), real tracks have no gaps"),
    PD(tof_min,     TOF_MIN_RANGE_M, 0, 1, "logic", "ToF readings clamped up to this m"),
    PD(tof_max,     TOF_MAX_RANGE_M, 0.5, 4, "logic", "ToF max range m: farther = no return"),
    PD(tof_bias_r,  DEF_TOF_BIAS_RIGHT_M, -0.1, 0.1, "logic", "right ToF bias m (reading - true), subtracted"),
    PD(tof_bias_f,  DEF_TOF_BIAS_FRONT_M, -0.1, 0.1, "logic", "front ToF bias m, subtracted (measured +7 mm at 200 mm)"),
    PD(tof_bias_l,  DEF_TOF_BIAS_LEFT_M, -0.1, 0.1, "logic", "left ToF bias m, subtracted"),
    PD(link_to_s,   0.5, 0.1, 10, "logic", "MANUAL mode: stop if no command/heartbeat for this long"),
    PD(hand_stop_mm, 40, 0, 200, "logic", "hand stop: all three ToF raw readings below this (mm) for 3 ticks in a row stop the run (cover the sensors); 0 = off"),
    PD(ctrl_min_ms, 68, 0, 200, "logic", "control tick at least this long (ms): 68 = the timing NN-map was trained and run25 was tuned at; 0 = as fast as the ToF (~36 ms)"),
    PD(model_vmax,  DEF_MODEL_VMAX, 0.05, 2, "logic", "max_linear_speed the models were trained with m/s (= sim max_linear_speed_mps)"),
    PD(nn_in_range, DEF_NN_INPUT_RANGE, 0.1, 4, "logic", "NN input normalisation m (from the model file)"),
    PD(pid_kp,      DEF_PID_KP, 0, 50, "pid", "Kp"),
    PD(pid_ki,      DEF_PID_KI, 0, 50, "pid", "Ki"),
    PD(pid_kd,      DEF_PID_KD, 0, 50, "pid", "Kd"),
    PD(pid_base,    DEF_PID_BASE_SPEED_FRAC, 0, 1, "pid", "cruise speed fraction of model_vmax"),
    PD(pid_clip,    DEF_PID_ERROR_CLIP_M, 0, 4, "pid", "error clip m"),
    PD(pid_ilim,    DEF_PID_INTEGRAL_LIMIT, 0, 10, "pid", "integral limit m*s"),
    PD(pid_dalpha,  DEF_PID_D_FILTER_ALPHA, 0, 1, "pid", "D low-pass alpha"),
    PD(pid_slow,    DEF_PID_SLOWDOWN_FRAC, 0, 1, "pid", "slowdown when turning"),
    PD(lf_kh,       DEF_LF_K_HEADING, 0, 20, "linefit", "k_heading"),
    PD(lf_kc,       DEF_LF_K_CENTER, 0, 100, "linefit", "k_center"),
    PD(lf_window_s, DEF_LF_WINDOW_S, 0.2, 10, "linefit", "window (seconds of wall points)"),
    PD(lf_base,     DEF_LF_BASE_SPEED_FRAC, 0, 1, "linefit", "cruise speed fraction"),
    PD(lf_maxrange, DEF_LF_MAX_POINT_RANGE_M, 0.1, 4, "linefit", "max point range m"),
    PD(lf_aim_deg,  DEF_LF_MAX_AIM_OFFSET_DEG, 0, 90, "linefit", "max aim offset deg"),
    PD(lf_spread,   DEF_LF_MIN_FIT_SPREAD_M, 0, 2, "linefit", "min fit spread m"),
    PD(lf_outlier,  DEF_LF_OUTLIER_M, 0, 1, "linefit", "outlier distance m"),
    PD(lf_acq_turn, DEF_LF_ACQUIRE_TURN_SPEED, 0, 1, "linefit", "acquire turn speed m/s"),
    PD(lf_parallel, DEF_LF_MAX_PARALLEL_DEG, 0, 90, "linefit", "max parallel deg"),
    PD(lf_rms,      DEF_LF_MAX_FIT_RMS_M, 0, 1, "linefit", "max fit rms m"),
    PD(lf_cone_deg, DEF_LF_CONE_HALF_DEG, 0, 30, "linefit", "ToF cone half angle for wall-point placement deg (0 = along the sensor axis)"),
    PD(lf_brake,    0.35, 0, 1, "linefit", "brake speed fraction (sim hard-coded 0.35)"),
    PD(lf_brake_m,  0.08, 0, 1, "linefit", "side brake margin m: a side reading this much shorter than the fitted wall = brake (0.04 braked 51 % of run 103; sim best 0.08)"),
    PD(lf_front_m,  0.30, 0, 1, "linefit", "front brake: full speed with this much free ahead (m), slower below; 0 = off"),
    PD(lf_fstop_m,  0.08, 0, 1, "linefit", "front brake: no forward speed at this front distance (m), turning still allowed"),
    // MODE LFH (LineFit with Hough wall finding): its own trained gains (LineFitHough/best_linefit_model.txt); the
    // other lf_* values (speed, brakes, ranges) are shared with LineFit.
    PD(lfh_kh,      0.548224, 0, 20, "linefit", "LF-Hough k_heading"),
    PD(lfh_kc,      3.2086, 0, 100, "linefit", "LF-Hough k_center"),
    PD(lfh_win_m,   0.27809, 0.05, 2, "linefit", "LF-Hough window (metres driven)"),
    PD(lfh_band_m,  0.00976994, 0.005, 0.05, "linefit", "LF-Hough: a wall's votes within +- this (m)"),
    PD(lfh_search,  42.2817, 8, 90, "linefit", "LF-Hough: search +- this many deg around the known axis"),
    PD(lf_window_m, DEF_LF_WINDOW_M, 0, 3, "linefit", "window in METRES of wall driven (0 = use lf_window_s)"),
    PD(lf_fallback, DEF_LF_FALLBACK, 0, 1, "linefit", "1 = PID steering when the wall fit is poor (tasks.txt A2)"),
    PD(lf_fb_qlo,   DEF_LF_FB_Q_LOW, 0, 1, "linefit", "fallback: switch to PID below this fit quality"),
    PD(lf_fb_qhi,   DEF_LF_FB_Q_HIGH, 0, 1, "linefit", "fallback: back to LineFit above this fit quality"),
    PD(lf_fb_kp,    DEF_LF_FB_KP, 0, 50, "linefit", "fallback PID Kp"),
    PD(lf_fb_ki,    DEF_LF_FB_KI, 0, 50, "linefit", "fallback PID Ki"),
    PD(lf_fb_kd,    DEF_LF_FB_KD, 0, 50, "linefit", "fallback PID Kd"),
    PD(lf_fb_base,  DEF_LF_FB_BASE_FRAC, 0, 1, "linefit", "fallback cruise fraction"),
    // Calibration speeds well inside what the wheels can do (the PID needs headroom; at the clamp it is open loop).
    PD(cal_speed,   0.5 * DEF_MAX_SPEED_MPS, 0.01, 1, "cal", "CAL DRIVE speed m/s (keep < 70 % of max_speed)"),
    PD(cal_turn,    0.4 * DEF_MAX_SPEED_MPS, 0.01, 1, "cal", "CAL SPIN wheel speed m/s (keep < 70 % of max_speed)"),
    PD(cal_step,    0.5 * DEF_MAX_SPEED_MPS, 0.01, 1, "cal", "CAL STEP / AUTOTUNE target m/s (clamped to 70 % of max_speed)"),
    PD(tel_div,     1, 1, 100, "sys", "telemetry every N control ticks"),
    PD(oled_run_ms, 0, 0, 10000, "sys", "OLED refresh while running ms, 0 = off (a redraw costs ~25 ms > one ToF period)"),
    PD(wifi_sta,    1, 0, 1, "sys", "0 = access point, 1 = join WIFI STA network (reboot)"),
};
#undef PD
static const int N_PARAMS = sizeof(PARAM_DEFS) / sizeof(PARAM_DEFS[0]);

static inline void ParamsSetDefaults(Params& p) {
    for (int i = 0; i < N_PARAMS; ++i) p.*(PARAM_DEFS[i].field) = PARAM_DEFS[i].def;
}
static inline int ParamFind(const char* name) {
    for (int i = 0; i < N_PARAMS; ++i) {
        const char* a = PARAM_DEFS[i].name; const char* b = name;
        while (*a && *b && *a == *b) { ++a; ++b; }
        if (!*a && !*b) return i;
    }
    return -1;
}
