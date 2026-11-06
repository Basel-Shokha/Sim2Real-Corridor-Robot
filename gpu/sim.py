#!/usr/bin/env python3
"""gpu/sim.py - batched NN-robot simulator in PyTorch (CPU here, CUDA on Kaggle). ADDED next to the C++ simulator;
the C++ code is unchanged and stays the reference.

It simulates many episodes at once (one tensor row per episode). A port of NN/Robot.hpp Robot::Step for the NN
controller with the training configuration (wheel_model pid, encoder_model 1, ToF min-over-cone model, emergency off):
  * pose history + ToF latency (age = tof_latency_s + U(0, jitter), pose interpolated),
  * ToF min over a cone of tof_rays rays against the walls, noise max(std, pct*d), dropout -> max range, clamp,
  * asymmetric glitch filter with a bounded hold,
  * collision = chassis or either wheel rectangle touching a wall (checked before moving, as in C++),
  * encoders = quantised ticks of the simulated wheels per control step,
  * 5-8-2 tanh NN, steer_smooth.h output smoothing, NoReverse,
  * firmware wheel PID (wheel_pid.h) every wheel_pid_period_ms -> PWM -> DC motor model (MotorModel.hpp) in
    sim_substeps sub-steps, slip, per-run wheel scale, pack scale and motor mismatch,
  * finish = chassis crossing the finish segment.
The scenarios (jittered walls, spawn, per-run hardware errors) come from gpu/scenarios.cpp with the same random
streams as tools/tune/evalrun.cpp, so the per-track results can be compared directly; only the per-tick noise
(ToF noise, dropout, latency jitter) uses torch's random generator.

  python gpu/sim.py SCENDIR MODEL [--device cuda] [--chunk 4096]
"""
import argparse
import json
import math
import os
import time

import torch

PI = math.pi


def load_model(path):
    nums, in_range = [], 4.0
    toks = open(path).read().split()
    i = 0
    while i < len(toks):
        if toks[i] == "input_range":
            in_range = float(toks[i + 1]); i += 2; continue
        try:
            nums.append(float(toks[i]))
        except ValueError:
            pass
        i += 1
    # topology 5 8 2 | right_angle track_width | w1 (5x8) b1 (8) w2 (8x2) b2 (2)
    assert nums[:3] == [5, 8, 2], "only 5-8-2 models"
    w = nums[5:]
    w1 = torch.tensor(w[0:40]).view(5, 8); b1 = torch.tensor(w[40:48])
    w2 = torch.tensor(w[48:64]).view(8, 2); b2 = torch.tensor(w[64:66])
    return w1, b1, w2, b2, in_range


def seg_cross(a1, a2, b1, b2):
    """Segments a (…,2) and b (…,2), broadcast; same parametric form as Robot::SegmentsIntersect."""
    rx, ry = a2[..., 0] - a1[..., 0], a2[..., 1] - a1[..., 1]
    sx, sy = b2[..., 0] - b1[..., 0], b2[..., 1] - b1[..., 1]
    cross = rx * sy - ry * sx
    qx, qy = b1[..., 0] - a1[..., 0], b1[..., 1] - a1[..., 1]
    ok = cross.abs() >= 1e-9
    cs = torch.where(ok, cross, torch.ones_like(cross))
    t = (qx * sy - qy * sx) / cs
    u = (qx * ry - qy * rx) / cs
    return ok & (t >= 0) & (t <= 1) & (u >= 0) & (u <= 1)


class Batch:
    def __init__(self, cfg, scen, walls_all, model, device, gen):
        self.c, self.dev, self.g = cfg, device, gen
        B = len(scen)
        self.B = B
        nw = max(s["nw"] for s in scen)
        W = torch.full((B, nw, 4), 1e4, dtype=torch.float32)  # padding: far away, never hit
        for b, s in enumerate(scen):
            W[b, :s["nw"]] = walls_all[s["woff"]:s["woff"] + s["nw"]]
        self.W = W.to(device)
        f = lambda key: torch.tensor([s[key] for s in scen], dtype=torch.float32, device=device)
        self.pos = torch.stack([f("x"), f("y")], 1)
        self.th = f("h")
        fin = torch.tensor([s["fin"] for s in scen], dtype=torch.float32, device=device)
        self.has_fin = fin[:, 0] > 0.5
        self.fin = fin[:, 1:].view(B, 2, 2)
        self.sab = torch.tensor([s["sab"] for s in scen], dtype=torch.float32, device=device)
        self.ws = torch.tensor([s["ws"] for s in scen], dtype=torch.float32, device=device)
        self.gain = (cfg["battery_v"] / cfg["motor_nominal_v"]) * f("pack")[:, None] * \
            torch.tensor([s["mm"] for s in scen], dtype=torch.float32, device=device)
        nz = torch.tensor([s["noise"] for s in scen], dtype=torch.float32, device=device)
        self.n_std, self.n_pct, self.n_drop, self.slip = nz[:, 0], nz[:, 1], nz[:, 2], nz[:, 3]
        w1, b1, w2, b2, self.in_range = model
        self.w1, self.b1, self.w2, self.b2 = (x.to(device) for x in (w1, b1, w2, b2))
        z = lambda *s: torch.zeros(*s, dtype=torch.float32, device=device)
        self.alive = torch.ones(B, dtype=torch.bool, device=device)
        self.finished = torch.zeros(B, dtype=torch.bool, device=device)
        self.done_step = torch.full((B,), -1, dtype=torch.long, device=device)
        rmax = cfg["tof_max_range_m"]
        self.dists = torch.full((B, 3), rmax, device=device); self.last_valid = self.dists.clone()
        self.hold = torch.zeros((B, 3), dtype=torch.long, device=device)
        self.hist_p = z(B, 8, 2); self.hist_th = z(B, 8); self.hist_n = 0
        self.turn = z(B); self.lin = z(B); self.out = z(B, 2)
        self.w = z(B, 2); self.dist = torch.zeros((B, 2), dtype=torch.float64, device=device)
        self.tp_pid = torch.zeros((B, 2), dtype=torch.long, device=device); self.tp_ctrl = self.tp_pid.clone()
        self.integ = z(B, 2); self.prev_e = z(B, 2); self.pwm = z(B, 2)
        self.pid_timer = 0.0
        self.mpt = math.pi * 2.0 * cfg["wheel_radius_m"] / cfg["enc_ticks_per_rev"]
        # sensor mounts and cone offsets
        self.mx = torch.tensor([cfg[f"sensor{i}_x"] for i in range(3)], device=device)
        self.my = torch.tensor([cfg[f"sensor{i}_y"] for i in range(3)], device=device)
        self.mdeg = torch.tensor([cfg[f"sensor{i}_deg"] for i in range(3)], device=device)
        n = int(cfg["tof_rays"]); ha = cfg["tof_cone_half_angle_rad"]
        self.cone = torch.tensor([0.0] if n == 1 else [((i / (n - 1)) * 2 - 1) * ha for i in range(n)], device=device)
        # body outline parts (chassis, left wheel, right wheel) in the robot frame
        F, R, H = cfg["chassis_front"], cfg["chassis_rear"], 0.5 * cfg["chassis_width"]
        cx, hl, hw = -cfg["wheel_offset_from_center_m"], 0.5 * cfg["wheel_length_m"], 0.5 * cfg["wheel_width_m"]
        parts = [[(F, -H), (F, H), (-R, H), (-R, -H)]]
        for side in (0.5, -0.5):
            cy = side * cfg["track_width_m"]
            parts.append([(cx + hl, cy - hw), (cx + hl, cy + hw), (cx - hl, cy + hw), (cx - hl, cy - hw)])
        self.parts = torch.tensor(parts, dtype=torch.float32, device=device)  # (3,4,2)

    def _corners(self, parts):
        c, s = torch.cos(self.th), torch.sin(self.th)
        x = self.pos[:, None, None, 0] + c[:, None, None] * parts[None, ..., 0] - s[:, None, None] * parts[None, ..., 1]
        y = self.pos[:, None, None, 1] + s[:, None, None] * parts[None, ..., 0] + c[:, None, None] * parts[None, ..., 1]
        return torch.stack([x, y], -1)  # (B, P, 4, 2)

    def _hits(self, corners, segs):
        """corners (B,P,4,2) edges vs segs (B,S,4) -> (B,) any intersection."""
        a1 = corners; a2 = torch.roll(corners, -1, dims=2)
        a1 = a1.reshape(self.B, -1, 1, 2); a2 = a2.reshape(self.B, -1, 1, 2)
        b1 = segs[:, None, :, 0:2]; b2 = segs[:, None, :, 2:4]
        return seg_cross(a1, a2, b1, b2).flatten(1).any(1)

    def _past_pose(self, age):
        """age (B,3) seconds -> pose (B,3,2), th (B,3); as Robot::PastPose."""
        dt, n = self.c["dt"], self.hist_n
        if n <= 1:
            return self.pos[:, None, :].expand(-1, 3, -1), self.th[:, None].expand(-1, 3)
        k = age / dt
        a = k.floor().long().clamp(max=n - 1)
        b = (a + 1).clamp(max=n - 1)
        f = (k - a.float()).clamp(0, 1)
        f = torch.where(a == b, torch.zeros_like(f), f)
        pa = torch.gather(self.hist_p, 1, a[..., None].expand(-1, -1, 2)); pb = torch.gather(self.hist_p, 1, b[..., None].expand(-1, -1, 2))
        ta = torch.gather(self.hist_th, 1, a); tb = torch.gather(self.hist_th, 1, b)
        d = tb - ta
        d = torch.where(d > PI, d - 2 * PI, d); d = torch.where(d < -PI, d + 2 * PI, d)
        p = pa + f[..., None] * (pb - pa)
        p = torch.where((age <= 0)[..., None], self.pos[:, None, :].expand(-1, 3, -1), p)
        th = torch.where(age <= 0, self.th[:, None].expand(-1, 3), ta + f * d)
        return p, th

    def _tof(self):
        c, B = self.c, self.B
        age = torch.full((B, 3), c["tof_latency_s"], device=self.dev)
        if c["tof_latency_jitter_s"] > 0:
            age = age + torch.rand((B, 3), generator=self.g, device=self.dev) * c["tof_latency_jitter_s"]
        sp, sth = self._past_pose(age) if c["tof_latency_s"] > 0 else (self.pos[:, None, :].expand(-1, 3, -1), self.th[:, None].expand(-1, 3))
        ox = sp[..., 0] + torch.cos(sth) * self.mx - torch.sin(sth) * self.my
        oy = sp[..., 1] + torch.sin(sth) * self.mx + torch.cos(sth) * self.my
        ang = sth + (self.mdeg + self.sab) * (PI / 180.0)
        ang = ang[..., None] + self.cone  # (B,3,R)
        rdx, rdy = torch.cos(ang), torch.sin(ang)
        W = self.W[:, None, None, :, :]  # (B,1,1,Wn,4)
        v1x = ox[..., None, None] - W[..., 0]; v1y = oy[..., None, None] - W[..., 1]
        v2x = W[..., 2] - W[..., 0]; v2y = W[..., 3] - W[..., 1]
        rdx_, rdy_ = rdx[..., None], rdy[..., None]
        cross = v2x * (-rdy_) - v2y * (-rdx_)
        ok = cross.abs() >= 1e-6
        cs = torch.where(ok, cross, torch.ones_like(cross))
        t1 = (v2x * v1y - v2y * v1x) / cs
        t2 = (v1x * (-rdy_) - v1y * (-rdx_)) / cs
        hit = ok & (t1 >= 0) & (t2 >= 0) & (t2 <= 1)
        rmax = c["tof_max_range_m"]
        d = torch.where(hit, t1, torch.full_like(t1, rmax)).amin(-1).amin(-1).clamp(max=rmax)  # (B,3)
        sigma = torch.maximum(self.n_std[:, None].expand(-1, 3), d * self.n_pct[:, None])
        d = d + torch.randn((B, 3), generator=self.g, device=self.dev) * sigma
        drop = torch.rand((B, 3), generator=self.g, device=self.dev) < self.n_drop[:, None]
        d = torch.where(drop, torch.full_like(d, rmax), d)
        return d.clamp(c["tof_min_range_m"], rmax)

    def step(self, s):
        c, dt, B = self.c, self.c["dt"], self.B
        act = self.alive & ~self.finished
        # pose history (index 0 = this step's pose)
        self.hist_p = torch.cat([self.pos[:, None, :], self.hist_p[:, :-1]], 1)
        self.hist_th = torch.cat([self.th[:, None], self.hist_th[:, :-1]], 1)
        self.hist_n = min(self.hist_n + 1, 8)
        raw = self._tof()
        jump = (raw > self.last_valid) & ((raw - self.last_valid) > c["tof_glitch_threshold_m"]) & (self.hold < int(c["glitch_hold_steps"]))
        self.dists = torch.where(jump, self.last_valid, raw)
        self.last_valid = torch.where(jump, self.last_valid, raw)
        self.hold = torch.where(jump, self.hold + 1, torch.zeros_like(self.hold))
        crash = self._hits(self._corners(self.parts), self.W) & act
        newly = crash & (self.done_step < 0)
        self.done_step = torch.where(newly, torch.full_like(self.done_step, s), self.done_step)
        self.alive = self.alive & ~crash
        act = self.alive & ~self.finished
        # encoders: quantised ticks since the last control step
        ticks = torch.floor(self.dist / self.mpt).long()
        enc = (ticks - self.tp_ctrl).float() * self.mpt / dt
        self.tp_ctrl = ticks
        # NN
        vmax = c["max_linear_speed"]
        inp = torch.cat([self.dists / self.in_range, (enc / vmax + 1.0) * 0.5], 1)
        h = torch.tanh(inp @ self.w1 + self.b1)
        o = torch.tanh(h @ self.w2 + self.b2) * vmax
        vl, vr = o[:, 0], o[:, 1]
        if c["steer_smooth"]:
            want_t, want_v = 0.5 * (vr - vl), 0.5 * (vr + vl)
            a = 1.0 - math.exp(-dt / c["steer_tau_s"]) if c["steer_tau_s"] > 0 else 1.0
            lp = self.turn + a * (want_t - self.turn)
            dm = c["steer_turn_accel"] * dt
            self.turn = self.turn + (lp - self.turn).clamp(-dm, dm)
            lm = c["steer_lin_accel"] * dt
            self.lin = self.lin + (want_v - self.lin).clamp(-lm, lm)
            vl, vr = self.lin - self.turn, self.lin + self.turn
            if c["steer_max_step"] > 0:
                ms = c["steer_max_step"]
                vl = self.out[:, 0] + (vl - self.out[:, 0]).clamp(-ms, ms)
                vr = self.out[:, 1] + (vr - self.out[:, 1]).clamp(-ms, ms)
                self.lin, self.turn = 0.5 * (vl + vr), 0.5 * (vr - vl)
            self.out = torch.stack([vl, vr], 1)
        m = 0.5 * (vl + vr)
        neg = m < 0
        vl = torch.where(neg, vl - m, vl); vr = torch.where(neg, vr - m, vr)  # NoReverse
        self._drive(torch.stack([vl, vr], 1) * c["speed_scale"], act)
        self.th = torch.where(self.th > PI, self.th - 2 * PI, self.th)
        self.th = torch.where(self.th <= -PI, self.th + 2 * PI, self.th)
        fin = self._hits(self._corners(self.parts[:1]), torch.cat([self.fin[:, 0], self.fin[:, 1]], 1)[:, None, :]) & self.has_fin & act
        newf = fin & (self.done_step < 0)
        self.done_step = torch.where(newf, torch.full_like(self.done_step, s), self.done_step)
        self.finished = self.finished | fin

    def _drive(self, targets, act):
        c = self.c
        n = max(1, int(c["sim_substeps"])); dt = c["dt"]; hstep = dt / n
        period = max(0.001, c["wheel_pid_period_ms"] / 1000.0)
        tgt = targets * period / self.mpt
        tau = torch.tensor([max(1e-4, c["motor_tau_l_s"]), max(1e-4, c["motor_tau_r_s"])], device=self.dev)
        k = torch.tensor([c["motor_k_l"], c["motor_k_r"]], device=self.dev)
        st = torch.tensor([c["motor_static_l"], c["motor_static_r"]], device=self.dev)
        brk = torch.tensor([c["motor_breakaway_l"], c["motor_breakaway_r"]], device=self.dev)
        lim = min(max(c["pwm_limit"], 0.0), c["pwm_max"])
        alpha = 1.0 - torch.exp(-hstep / tau)
        actf = act.float()[:, None]
        for _ in range(n):
            if self.pid_timer <= 1e-6:
                ticks = torch.floor(self.dist / self.mpt).long()
                meas = (ticks - self.tp_pid).float(); self.tp_pid = ticks
                e = tgt - meas
                ff = torch.sign(tgt) * c["wheel_ff_static"] + c["wheel_ff_gain"] * tgt
                ti = self.integ + e
                u = ff + c["wheel_kp"] * e + c["wheel_ki"] * ti + c["wheel_kd"] * (e - self.prev_e)
                sat = (u > lim) | (u < -lim)
                u = u.clamp(-lim, lim)
                self.integ = torch.where(sat, self.integ, ti)
                self.prev_e = e
                off = tgt.abs() < 0.01
                self.integ = torch.where(off, torch.zeros_like(self.integ), self.integ)
                self.prev_e = torch.where(off, torch.zeros_like(self.prev_e), self.prev_e)
                pwm = torch.sign(u) * torch.floor(u.abs() + 0.5)  # lroundf
                self.pwm = torch.where(off, torch.zeros_like(pwm), pwm)
                self.pid_timer += period
            self.pid_timer -= hstep
            a = self.pwm.abs()
            at_rest = self.w.abs() < 1e-4
            ss = torch.sign(self.pwm) * k * (a - st) * self.gain
            ss = torch.where((a <= st) | (at_rest & (a <= brk)), torch.zeros_like(ss), ss)
            prev = self.w
            self.w = (self.w + (ss - self.w) * alpha) * actf + self.w * (1 - actf)
            self.dist = self.dist + (self.w * hstep * actf).double()
            slip = 1.0 - torch.clamp(self.slip[:, None] * (self.w - prev).abs() / hstep, max=0.15)
            vg = self.w * slip * self.ws
            v = 0.5 * (vg[:, 0] + vg[:, 1]); om = (vg[:, 1] - vg[:, 0]) / c["track_width_m"]
            self.pos = self.pos + torch.stack([v * torch.cos(self.th), v * torch.sin(self.th)], 1) * hstep * act.float()[:, None]
            self.th = self.th + om * hstep * act.float()


def run(scendir, model_path, device="cpu", chunk=4096, seed=1, max_steps=None):
    cfg = json.load(open(os.path.join(scendir, "config.json")))
    meta = json.load(open(os.path.join(scendir, "scen.json")))
    walls = torch.from_numpy(__import__("numpy").fromfile(os.path.join(scendir, "walls.bin"), dtype="float32")).view(-1, 4)
    model = load_model(model_path)
    scen = meta["scenarios"]
    order = sorted(range(len(scen)), key=lambda i: scen[i]["nw"])  # similar wall counts per chunk: less padding
    res = [None] * len(scen)
    g = torch.Generator(device=device); g.manual_seed(seed)
    steps_max = max_steps or int(cfg["max_steps"])
    t0 = time.time(); total_steps = 0
    for k in range(0, len(order), chunk):
        idx = order[k:k + chunk]
        b = Batch(cfg, [scen[i] for i in idx], walls, model, device, g)
        s = 0
        with torch.no_grad():
            while s < steps_max:
                b.step(s)
                s += 1
                if s % 50 == 0 and not bool((b.alive & ~b.finished).any()):
                    break
        total_steps += s * len(idx)
        for j, i in enumerate(idx):
            crashed = not bool(b.alive[j]); fin = bool(b.finished[j])
            res[i] = (crashed, fin, (int(b.done_step[j]) + 1) * cfg["dt"] if b.done_step[j] >= 0 else steps_max * cfg["dt"])
    return meta, res, time.time() - t0, total_steps


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("scendir"); ap.add_argument("model")
    ap.add_argument("--device", default="cuda" if torch.cuda.is_available() else "cpu")
    ap.add_argument("--chunk", type=int, default=4096); ap.add_argument("--seed", type=int, default=1)
    a = ap.parse_args()
    meta, res, secs, steps = run(a.scendir, a.model, a.device, a.chunk, a.seed)
    agg = {}
    for s, r in zip(meta["scenarios"], res):
        key = (meta["tracks"][s["track"]], s["mult"])
        n, c, f, tt = agg.get(key, (0, 0, 0, 0.0))
        agg[key] = (n + 1, c + r[0], f + r[1], tt + (r[2] if r[1] else 0.0))
    for (t, m), (n, c, f, tt) in sorted(agg.items()):
        print(f"R,{t},{m:g},{n},{c},{f},{tt / f if f else 0:.2f}")
    print(f"# {len(res)} episodes in {secs:.1f} s on {a.device}")


if __name__ == "__main__":
    main()
