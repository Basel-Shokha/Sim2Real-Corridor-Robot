// calib_types.h - calibration state (kept in a header so the Arduino IDE's generated prototypes,
// which are inserted before the first function of the .ino, can see these types).
#pragma once
#include <stdint.h>

enum class Cal : uint8_t { NONE, TICKS, DRIVE, SPIN, MAXSPEED, FF, STEP, AUTOTUNE, TOF, DIR };
struct CalState {
    Cal type = Cal::NONE;
    int phase = 0;
    uint32_t t0 = 0, tlast = 0;
    int64_t c0[2] = {0, 0};
    float arg = 0, arg2 = 0;
    // results / suggestions (applied by CAL APPLY)
    bool has_sugg = false;
    char sugg_name[4][16] = {}; float sugg_val[4] = {}; int n_sugg = 0;
    // FF sweep
    int pwm = 0; float best_static[2] = {-1, -1}; float sx[2] = {}, sy[2] = {}, sxx[2] = {}, sxy[2] = {}; int sn[2] = {};
    // drive / spin results
    int64_t dticks[2] = {0, 0}; float enc_rot = 0;
    // saturation / symmetry bookkeeping for DRIVE, SPIN, STEP (a run at the PWM clamp is open loop: untrusted)
    int sat_n = 0, run_n = 0; bool trusted = true;
    float dir = 1.0f;  // CAL FF REV: -1
    // autotune
    int at_iter = 0; float at_best_cost = 1e9, at_best[3] = {}; float at_cand[3] = {}, at_orig[3] = {}; bool at_done = false;
    // tof
    int tof_n = 0, tof_target = 0; double tsum[3] = {}, tsq[3] = {}; int tcnt[3] = {}, tdrop[3] = {}; uint16_t tmin[3] = {}, tmax[3] = {};
};
