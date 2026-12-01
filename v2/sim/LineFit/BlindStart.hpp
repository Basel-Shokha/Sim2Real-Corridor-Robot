// BlindStart.hpp - the start rule used while a controller has no corridor axis yet (Nov 28 2026).
// Identical copies in LineFit/, LineFitHough/, PID/ and NNMap/ (like MotorModel.hpp); firmware port:
// firmware/newest_firmware/controllers.h BlindStart.
//
// Gap-aware steering error for the PID law on the two side readings:
//   both readings plausible (< width_m + margin_m) -> err = left - right (the plain PID error);
//   one reads far (a gap / no wall)                 -> follow the wall that IS seen at width_m / 2: the far reading is
//                                                      replaced by its mirror, what it would read with the robot at
//                                                      half the expected width from the seen wall;
//   both far                                        -> mode 3: the caller drives straight (turn 0, PID state frozen).
// Slow start (LineFit family only): base speed = v_min + speed_frac * (v_max - v_min) until the first fit.
// Off unless a model file turns it on ("blind_start 1" in LineFit models, "gap_aware 1" in PID models).
//
// v2 (Dec 2026): which side is "open" can be decided by a JUMP instead of a far reading (bs_jump_m > 0 in the model):
//   a side becomes open only when its reading jumps up by more than jump_m from the previous tick's reading (a gap or
//   an opening starts); it stays open until the reading drops back near the value it had before the jump (below
//   ref + jump_m / 2), or a wall is seen again after a no-echo start. A side that is far only because the corridor is
//   wide changes slowly, never jumps, and counts as a normal wall, so the robot centres between both walls instead of
//   hugging one. A reading >= nowall_m (no echo) counts as open in either rule. bs_jump_m 0 = the old rule above.
#pragma once
#include <cmath>

struct BlindStart {
    bool on = false;
    float width_m = 0.20f;     // expected corridor width (training tracks: 18-20 cm)
    float margin_m = 0.10f;    // a side reading >= width_m + margin_m is "far" (a gap or no wall)
    float speed_frac = 0.25f;  // slow start
    float jump_m = 0.0f;       // v2: > 0 = the jump rule (an opening = a reading that jumps up by more than jump_m)
    float nowall_m = 1.0f;     // v2 jump rule: a reading >= nowall_m is no wall at all (open)
    // v2 jump rule state, per side: the reading before the jump (ref < 0 = none yet) and whether the side is open.
    mutable float ref_l = -1.0f, ref_r = -1.0f;
    mutable bool open_l = false, open_r = false;
    void ResetJump() const { ref_l = ref_r = -1.0f; open_l = open_r = false; }
    // Reading each side sensor gives with the robot parallel to a wall at width_m / 2 from the axle midline.
    float target_l = 0.13f, target_r = 0.13f;

    // ml, mr: (y_m, angle_deg) of the left (+angle) and right (-angle) side sensors.
    void SetTargets(float yl, float al_deg, float yr, float ar_deg) {
        const float d2r = 3.14159265f / 180.0f;
        float h = 0.5f * width_m;
        float sl = std::fabs(std::sin(al_deg * d2r)), sr = std::fabs(std::sin(ar_deg * d2r));
        target_l = sl > 0.1f ? (h - yl) / sl : h;
        target_r = sr > 0.1f ? (h + yr) / sr : h;
    }
    // Returns 0 both seen, 1 only left seen, 2 only right seen, 3 both far. err = the PID error to use (modes 0-2).
    // v2 jump rule, one side, once per control tick: true = this side is open.
    bool Open(float d, float& ref, bool& open) const {
        if (d >= nowall_m) { open = true; return true; }          // no echo: open (ref keeps the last wall reading)
        if (ref < 0.0f) { ref = d; open = false; return false; }  // first wall reading: a wall
        if (!open) {
            if (d - ref > jump_m) open = true;                    // jumped up: an opening starts, ref = the wall before it
            else ref = d;                                          // a wall, however far: follow it slowly
        } else if (d < ref + 0.5f * jump_m) {                      // back near the old value: the wall is there again
            open = false; ref = d;
        }
        return open;
    }
    int Error(float dl, float dr, float& err) const {
        const float far = width_m + margin_m;
        const bool l = jump_m > 0.0f ? !Open(dl, ref_l, open_l) : dl < far;
        const bool r = jump_m > 0.0f ? !Open(dr, ref_r, open_r) : dr < far;
        if (l && r) { err = dl - dr; return 0; }
        if (l) { err = dl - (target_r + (target_l - dl)); return 1; }
        if (r) { err = (target_l + (target_r - dr)) - dr; return 2; }
        err = 0.0f;
        return 3;
    }
};
