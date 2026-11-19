// train.cpp - trains the NN-map controller (docs/design_nn_map.md). Run inside NNMap/ (reads sim_config.txt,
// error_params.txt, ../tracks via tracks/). Build: make (or see Makefile).
//
//   train --phase teacher   [--trials 10]            how well the teacher itself drives (must be ~0 crashes)
//   train --phase gradcheck                          backprop vs finite differences
//   train --phase dagger    [--iters 6 --episodes 4 --epochs 25 --out best_nnmap_model.txt --resume none]
//        1. imitation (DAgger): the teacher (true pose + centreline) labels what to do at every state; iteration 0
//           the teacher drives (with random steering disturbances, so the data also shows how to recover:
//           DART, Laskey et al. 2017), later iterations the NETWORK drives more and more and the teacher only
//           labels the states the network reaches. The data of all iterations is kept; the net is refitted.
//   train --phase es        [--gens 300 --pairs 24 --sigma 0.01 --lr 0.003 --tracks-per-gen 24 --crash-extra 3000]
//        2. evolution strategies (Salimans et al. 2017) on the SAME reward as the NN (progress, centred, parallel,
//           crash penalty, smoothness, wobble, approach, finish + speed bonus): antithetic weight perturbations,
//           ranked, Adam step. Checkpoint = fewest crashes on the training tracks (ties: higher score).
//           A run scores ~15 000, the NN's crash_penalty is only 200: ranked on that alone, ES traded crashes for
//           speed (12 -> 21-39 crashes / 320 in 20 min). So each crash costs --crash-extra more in the ES ranking.
//   train --phase eval      [--model F --trials 10 --tracks train|heldout|all|a,b]
// Common: --tracks SET (train), --seed N, --max-s S (episode cap in training, default 90 s), --threads N.
#include "Types.hpp"
#include "Raycast.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "Spawn.hpp"
#include "SimConfig.hpp"
#include "MapTrain.hpp"
#include "Teacher.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <string>
#include <vector>
#include <omp.h>

static std::atomic<bool> g_stop(false);
static void OnSig(int) { g_stop = true; }

static inline unsigned SeedMix(unsigned a, unsigned b) {
    unsigned h = a * 0x9E3779B9u ^ (b + 0x85EBCA6Bu + (a << 6) + (a >> 2));
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
    return h;
}

static int g_rewind = 0;  // rewind tries per run for the teacher (--t-rewind, 16 Nov)

struct Args {
    std::string phase = "dagger", tracks = "train", out = "best_nnmap_model.txt", resume = "", model = "best_nnmap_model.txt";
    unsigned seed = 0;
    int trials = 10, iters = 6, episodes = 4, epochs = 25, rec_every = 2, cap = 250000, gens = 300, pairs = 24;
    int tracks_per_gen = 24, eval_every = 10, eval_trials = 4, seconds = 0;
    float t_ref = -1, t_true = -1, t_look = -1, t_slow = -1, t_min = -1, t_kap = -1;
    int t_plan = 0, t_horizon = 22, t_nw = 11, t_split = 5;
    float t_centre = 0.0f, t_need = -1, t_slow2 = 0, t_tau = 0, t_filter = 0, t_cap = 0, t_halfw = 0, t_cworth = -1, t_ccap = -1;
    float crash_extra = 3000.0f;
    int sel_centre = 0;  // ES checkpoints: 1 = also keep a model that centres better at no more crashes (Nov 15)
    float max_s = 90.0f, sigma = 0.01f, lr = 0.003f, dagger_lr = 2e-3f, dart = 0.15f, wd = 0.002f;
};

static Args Parse(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        std::string k = argv[i];
        auto nx = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (k == "--phase") a.phase = nx();
        else if (k == "--tracks") a.tracks = nx();
        else if (k == "--out") a.out = nx();
        else if (k == "--resume") a.resume = nx();
        else if (k == "--model") a.model = nx();
        else if (k == "--seed") a.seed = (unsigned)std::stoul(nx());
        else if (k == "--trials") a.trials = std::stoi(nx());
        else if (k == "--iters") a.iters = std::stoi(nx());
        else if (k == "--episodes") a.episodes = std::stoi(nx());
        else if (k == "--epochs") a.epochs = std::stoi(nx());
        else if (k == "--rec-every") a.rec_every = std::stoi(nx());
        else if (k == "--cap") a.cap = std::stoi(nx());
        else if (k == "--gens") a.gens = std::stoi(nx());
        else if (k == "--pairs") a.pairs = std::stoi(nx());
        else if (k == "--tracks-per-gen") a.tracks_per_gen = std::stoi(nx());
        else if (k == "--eval-every") a.eval_every = std::stoi(nx());
        else if (k == "--eval-trials") a.eval_trials = std::stoi(nx());
        else if (k == "--seconds") a.seconds = std::stoi(nx());
        else if (k == "--max-s") a.max_s = std::stof(nx());
        else if (k == "--sigma") a.sigma = std::stof(nx());
        else if (k == "--lr") a.lr = std::stof(nx());
        else if (k == "--dagger-lr") a.dagger_lr = std::stof(nx());
        else if (k == "--crash-extra") a.crash_extra = std::stof(nx());
        else if (k == "--sel-centre") a.sel_centre = std::stoi(nx());
        else if (k == "--dart") a.dart = std::stof(nx());
        else if (k == "--wd") a.wd = std::stof(nx());
        else if (k == "--t-ref") a.t_ref = std::stof(nx());
        else if (k == "--t-plan") a.t_plan = std::stoi(nx());
        else if (k == "--t-horizon") a.t_horizon = std::stoi(nx());
        else if (k == "--t-split") a.t_split = std::stoi(nx());  // ticks of the first plan segment (5 x 68 ms = 0.34 s)
        else if (k == "--t-nw") a.t_nw = std::stoi(nx());
        else if (k == "--t-centre") a.t_centre = std::stof(nx());
        else if (k == "--t-slowplan") a.t_slow2 = std::stof(nx());
        else if (k == "--t-rewind") g_rewind = std::stoi(nx());
        else if (k == "--t-halfw") a.t_halfw = std::stof(nx());
        else if (k == "--t-cap") a.t_cap = std::stof(nx());
        else if (k == "--t-filter") a.t_filter = std::stoi(nx());
        else if (k == "--t-tau") a.t_tau = std::stof(nx());
        else if (k == "--t-need") a.t_need = std::stof(nx());
        else if (k == "--t-cworth") a.t_cworth = std::stof(nx());
        else if (k == "--t-ccap") a.t_ccap = std::stof(nx());
        else if (k == "--t-true") a.t_true = std::stof(nx());
        else if (k == "--t-look") a.t_look = std::stof(nx());
        else if (k == "--t-slow") a.t_slow = std::stof(nx());
        else if (k == "--t-min") a.t_min = std::stof(nx());
        else if (k == "--t-kappa") a.t_kap = std::stof(nx());
        else if (k == "--threads") omp_set_num_threads(std::stoi(nx()));
        else std::cerr << "unknown argument " << k << " ignored\n";
    }
    return a;
}

static std::vector<std::string> TrackNames(const SimConfig& c, const std::string& set) {
    std::vector<std::string> n;
    if (set == "train") n = c.train_tracks;
    else if (set == "heldout") n = c.heldout_tracks;
    else if (set == "all") { n = c.train_tracks; n.insert(n.end(), c.heldout_tracks.begin(), c.heldout_tracks.end()); }
    else n = SplitTrackList(set);
    return n;
}

// One episode's world: jittered walls, spawn pose, this run's hardware errors. Same recipe as evalrun / NN train.
struct Episode {
    std::vector<Wall> walls;
    std::mt19937 rng;
    Robot bot;
};

static void SetupEpisode(Episode& e, const LoadedTrack& t, const SimConfig& cfg, const MapBrain& brain, unsigned seed,
                         unsigned spawn_seed, bool random_spawn) {
    e.rng.seed(seed);
    e.walls = PerturbTrack(t.walls, cfg.wall_noise_std_m, e.rng);
    Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading);
    float sh = t.spawn_heading;
    if (random_spawn) { std::mt19937 s(spawn_seed); RandomSpawn(t, cfg, e.walls, s, sp, sh); }
    e.bot.brain = brain;
    e.bot.Reset(sp, sh, cfg.tof_max_range_m);
    e.bot.SampleHardwareBias(cfg, e.rng);
}

static void TeacherWheels(const MapBrain& b, float v, float w, float& vl, float& vr) {
    float o[2];
    float fv = std::clamp((v - b.P.v_min) / (b.P.top_speed - b.P.v_min), 1e-4f, 1.0f - 1e-4f);
    o[0] = std::log(fv / (1.0f - fv));
    o[1] = std::atanh(std::clamp(w / b.P.omega_max, -0.9999f, 0.9999f));
    nnmap::Wheels(b.P, o, vl, vr);  // exactly the network's output mapping
}

// ---- evaluation: who drives = network (teacher == nullptr) or the teacher --------------------------------------
// Centring (Nov 15): |centre error| over the ticks the robot drives roughly parallel to the track (|heading error| < 8 deg)
// after its first second: on straights that is "how far from the middle it holds itself".
struct EvalResult { int n = 0, crashes = 0, finishes = 0; double time_sum = 0, c_abs = 0, c_sq = 0; long c_n = 0; };

static std::map<std::string, EvalResult> Evaluate(const MapBrain& brain, const std::vector<LoadedTrack>& tracks,
                                                  const SimConfig& cfg, int trials, int seed_base, const Teacher* teacher,
                                                  float max_s) {
    struct Job { int t, k; };
    std::vector<Job> jobs;
    for (int ti = 0; ti < (int)tracks.size(); ++ti) for (int k = 0; k < trials; ++k) jobs.push_back({ti, k});
    std::vector<int> crash(jobs.size()), fin(jobs.size());
    std::vector<float> tm(jobs.size());
    std::vector<double> cab(jobs.size()), csq(jobs.size());
    std::vector<long> cnn(jobs.size());
    int steps_cap = std::min(cfg.MaxSteps(), (int)(max_s / SIMULATION_DT));
#pragma omp parallel for schedule(dynamic, 1)
    for (int j = 0; j < (int)jobs.size(); ++j) {
        const LoadedTrack& t = tracks[jobs[j].t];
        int k = jobs[j].k;
        Episode e;
        SetupEpisode(e, t, cfg, brain, seed_base + k, 777 + k * 31 + jobs[j].t, k > 0);
        const Wall* f = t.finish.has_finish ? &t.finish.segment : nullptr;
        int s = 0;
        // Rewind search (g_rewind > 0, teacher only): keep a copy of the episode at every tick; on a crash go back
        // 2, 4, 8, 16, 32 ticks (growing with the tries) and forbid the moves already taken there, up to g_rewind tries.
        std::vector<Episode> snap; std::vector<std::vector<int>> bans; std::vector<int> took;
        int tries = 0;
        for (; s < steps_cap; ++s) {
            if (teacher) {
                if (g_rewind > 0) {
                    if ((int)snap.size() <= s) { snap.resize(s + 1); bans.resize(s + 1); took.resize(s + 1, -1); }
                    snap[s] = e;
                    Teacher::ban = &bans[s];
                }
                float v, w;
                Teacher::choice = -1;
                teacher->Act(t.guide, e.walls, e.bot.pos, e.bot.theta, brain.P.top_speed, brain.P.omega_max, v, w,
                             e.bot.last_eff_v_l, e.bot.last_eff_v_r, &e.bot.steer);
                Teacher::ban = nullptr;
                if (g_rewind > 0) took[s] = Teacher::choice;
                e.bot.teacher_drive = true;
                TeacherWheels(e.bot.brain, v, w, e.bot.teacher_l, e.bot.teacher_r);
            }
            e.bot.Step(e.walls, cfg, e.rng, f);
            if (teacher && g_rewind > 0 && !e.bot.alive && tries < g_rewind) {
                const int back = 2 << std::min(tries / 3, 4);
                const int r = std::max(0, s - back);
                ++tries;
                e = snap[r];
                if (took[r] >= 0) bans[r].push_back(took[r]);
                for (int q = r + 1; q <= s && q < (int)bans.size(); ++q) bans[q].clear();
                s = r - 1;
                continue;
            }
            if (!e.bot.alive || e.bot.finished) break;
            if ((s + 1) * SIMULATION_DT > 1.0f) {
                auto q = t.guide.At(e.bot.pos, e.bot.theta);
                if (q.ok && std::abs(q.heading_err) < 8.0f * (PI_F / 180.0f)) {
                    cab[j] += std::abs(q.center_err); csq[j] += q.center_err * q.center_err; cnn[j]++;
                }
            }
        }
        if (teacher && !e.bot.alive && std::getenv("NNMAP_DEBUG")) {
            auto q = t.guide.At(e.bot.pos, e.bot.theta);
            std::printf("crash %s trial %d t %.2f s %.2f centre %.3f heading %.1f deg, d %.3f %.3f %.3f\n", t.name.c_str(), k,
                        (s + 1) * SIMULATION_DT, q.s, q.center_err, q.heading_err * 57.3f, e.bot.dists[0], e.bot.dists[1], e.bot.dists[2]);
        }
        crash[j] = !e.bot.alive;
        fin[j] = e.bot.finished;
        tm[j] = (s + 1) * SIMULATION_DT;
    }
    std::map<std::string, EvalResult> r;
    for (size_t j = 0; j < jobs.size(); ++j) {
        EvalResult& x = r[tracks[jobs[j].t].name];
        x.n++; x.crashes += crash[j]; x.finishes += fin[j]; x.c_abs += cab[j]; x.c_sq += csq[j]; x.c_n += cnn[j];
        if (fin[j]) x.time_sum += tm[j];
    }
    return r;
}

static EvalResult Total(const std::map<std::string, EvalResult>& r) {
    EvalResult t;
    for (auto& kv : r) { t.n += kv.second.n; t.crashes += kv.second.crashes; t.finishes += kv.second.finishes; t.time_sum += kv.second.time_sum;
                         t.c_abs += kv.second.c_abs; t.c_sq += kv.second.c_sq; t.c_n += kv.second.c_n; }
    return t;
}

static void PrintEval(const std::map<std::string, EvalResult>& r, bool per_track) {
    if (per_track)
        for (auto& kv : r)
            std::printf("  %-22s crash %2d/%d  finish %2d  mean finish %.1f s\n", kv.first.c_str(), kv.second.crashes,
                        kv.second.n, kv.second.finishes, kv.second.finishes ? kv.second.time_sum / kv.second.finishes : 0.0);
    EvalResult t = Total(r);
    std::printf("TOTAL crash %d/%d = %.1f %%, finished %d, mean finish %.2f s\n", t.crashes, t.n, 100.0 * t.crashes / std::max(1, t.n),
                t.finishes, t.finishes ? t.time_sum / t.finishes : 0.0);
    if (t.c_n) std::printf("CENTRE mean |err| %.2f mm, rms %.2f mm over %ld parallel ticks\n", 1000.0 * t.c_abs / t.c_n,
                           1000.0 * std::sqrt(t.c_sq / t.c_n), t.c_n);
    std::fflush(stdout);
}

// ---- gradient check ----------------------------------------------------------------------------------------------
static int GradCheck(const SimConfig& cfg) {
    MapBrain b(cfg, 7);
    std::mt19937 r(3);
    std::normal_distribution<float> N(0.0f, 0.6f);
    float* w = b.Flat();
    for (int i = 0; i < net::NW; ++i) w[i] += 0.3f * N(r);
    maptrain::Sample s;
#ifdef NNLF
    for (int i = 0; i < nnlf::NI; ++i) s.in.x[i] = N(r);
    s.tv = 0.8f; s.tw = -0.3f;
#else
    s.in.n = 23;
    for (int p = 0; p < s.in.n; ++p) for (int i = 0; i < nnmap::FI; ++i) s.in.p[p][i] = N(r);
    s.in.wheels[0] = 0.4f; s.in.wheels[1] = 0.7f; s.tv = 0.8f; s.tw = -0.3f;
    for (int i = 0; i < nnmap::XI; ++i) s.in.extra[i] = N(r);  // NNMAP_XI experiments
#endif
    net::Weights g{};
    std::memset(&g, 0, sizeof g);
    maptrain::LossGrad(b.W, s, &g);
    // the analytic forward must equal the firmware forward
    float o[2]; net::Forward(b.W, s.in, o);
    float pv, pw; maptrain::LossGrad(b.W, s, nullptr, &pv, &pw);
    std::printf("forward check: firmware sigmoid %.7f tanh %.7f, trainer %.7f %.7f\n", 1 / (1 + std::exp(-o[0])), std::tanh(o[1]), pv, pw);
    const float* ga = reinterpret_cast<const float*>(&g);
    double worst = 0;
    int bad = 0;
    for (int i = 0; i < net::NW; i += 7) {
        float keep = w[i], h = 1e-3f;
        w[i] = keep + h; float lp = maptrain::LossGrad(b.W, s, nullptr);
        w[i] = keep - h; float lm = maptrain::LossGrad(b.W, s, nullptr);
        w[i] = keep;
        double num = (lp - lm) / (2 * h), err = std::abs(num - ga[i]) / std::max(1e-3, std::abs(num) + std::abs(ga[i]));
        if (err > worst) worst = err;
        if (err > 0.05 && std::abs(num - ga[i]) > 1e-4) ++bad;
    }
    std::printf("gradient check: worst relative error %.4f, %d bad of %d checked\n", worst, bad, net::NW / 7 + 1);
    return bad ? 1 : 0;
}

// ---- DAgger ------------------------------------------------------------------------------------------------------
static void Collect(const MapBrain& brain, const std::vector<LoadedTrack>& tracks, const SimConfig& cfg, const Teacher& T,
                    const Args& a, int iter, float beta, std::vector<maptrain::Sample>& out, int& crashes, int& episodes) {
    struct Job { int t, e; };
    std::vector<Job> jobs;
    for (int ti = 0; ti < (int)tracks.size(); ++ti) for (int e = 0; e < a.episodes; ++e) jobs.push_back({ti, e});
    int nth = omp_get_max_threads();
    std::vector<std::vector<maptrain::Sample>> buf(nth);
    std::atomic<int> cr(0);
    int steps_cap = std::min(cfg.MaxSteps(), (int)(a.max_s / SIMULATION_DT));
    const int CHUNK = 40;  // who drives is decided per second of driving, not per tick
#pragma omp parallel for schedule(dynamic, 1)
    for (int j = 0; j < (int)jobs.size(); ++j) {
        const LoadedTrack& t = tracks[jobs[j].t];
        unsigned sd = SeedMix(a.seed, SeedMix(iter * 1000003u + 17u, jobs[j].t * 131u + jobs[j].e));
        Episode e;
        SetupEpisode(e, t, cfg, brain, sd, sd ^ 0x5bd1e995u, jobs[j].e > 0);
        std::mt19937 pr(sd ^ 0x1234567u);
        std::uniform_real_distribution<float> U(0.0f, 1.0f);
        std::normal_distribution<float> N(0.0f, 1.0f);
        const Wall* f = t.finish.has_finish ? &t.finish.segment : nullptr;
        bool teacher_drives = true;
        float dart = 0.0f;
        auto& my = buf[omp_get_thread_num()];
        for (int s = 0; s < steps_cap; ++s) {
            if (s % CHUNK == 0) teacher_drives = U(pr) < beta;
            float v, w;
            T.Act(t.guide, e.walls, e.bot.pos, e.bot.theta, brain.P.top_speed, brain.P.omega_max, v, w,
                  e.bot.last_eff_v_l, e.bot.last_eff_v_r, &e.bot.steer);
            e.bot.teacher_drive = teacher_drives;
            if (teacher_drives) {
                dart = 0.95f * dart + 0.31f * a.dart * brain.P.omega_max * N(pr);  // slow random steering error
                TeacherWheels(e.bot.brain, v, std::clamp(w + dart, -brain.P.omega_max, brain.P.omega_max), e.bot.teacher_l, e.bot.teacher_r);
            }
            e.bot.Step(e.walls, cfg, e.rng, f);
            if (!e.bot.alive) { cr++; break; }
            if (s % a.rec_every == 0) {
                maptrain::Sample smp;
                e.bot.brain.BuildInputs(smp.in);
                smp.tv = std::clamp((v - brain.P.v_min) / (brain.P.top_speed - brain.P.v_min), 0.0f, 1.0f);
                smp.tw = w / brain.P.omega_max;
                my.push_back(smp);
            }
            if (e.bot.finished) break;
        }
    }
    crashes = cr; episodes = (int)jobs.size();
    std::mt19937 rr(SeedMix(a.seed, 99u + iter));
    for (auto& b : buf)
        for (auto& smp : b) {
            if ((int)out.size() < a.cap) out.push_back(smp);
            else out[rr() % out.size()] = smp;  // over the cap: replace a random old sample
        }
}

static void Fit(MapBrain& brain, std::vector<maptrain::Sample>& data, const Args& a, int iter) {
    std::mt19937 rr(SeedMix(a.seed, 7u + iter));
    std::vector<int> idx(data.size());
    std::iota(idx.begin(), idx.end(), 0);
    std::shuffle(idx.begin(), idx.end(), rr);
    int nval = std::max(1, (int)idx.size() / 20);
    std::vector<int> val(idx.begin(), idx.begin() + nval), tr(idx.begin() + nval, idx.end());
    maptrain::Adam opt;
    const int B = 256;
    int nth = omp_get_max_threads();
    std::vector<net::Weights> tg(nth);
    for (int ep = 0; ep < a.epochs && !g_stop; ++ep) {
        std::shuffle(tr.begin(), tr.end(), rr);
        float lr = a.dagger_lr * (0.2f + 0.8f * (1.0f - (float)ep / a.epochs));
        double tl = 0;
        for (size_t b0 = 0; b0 < tr.size(); b0 += B) {
            int nb = (int)std::min<size_t>(B, tr.size() - b0);
            for (auto& g : tg) std::memset(&g, 0, sizeof g);
            double bl = 0;
#pragma omp parallel for reduction(+ : bl)
            for (int i = 0; i < nb; ++i) bl += maptrain::LossGrad(brain.W, data[tr[b0 + i]], &tg[omp_get_thread_num()]);
            tl += bl;
            std::vector<float> g(net::NW, 0.0f);
            for (auto& t : tg) { const float* p = reinterpret_cast<const float*>(&t); for (int k = 0; k < net::NW; ++k) g[k] += p[k] / nb; }
            opt.Step(brain.Flat(), g.data(), net::NW, lr);
        }
        if (ep % 5 == 4 || ep == a.epochs - 1) {
            double vl = 0;
#pragma omp parallel for reduction(+ : vl)
            for (int i = 0; i < (int)val.size(); ++i) vl += maptrain::LossGrad(brain.W, data[val[i]], nullptr);
            std::printf("    epoch %d: train loss %.4f, validation loss %.4f\n", ep + 1, tl / tr.size(), vl / val.size());
            std::fflush(stdout);
        }
    }
}

// ---- ES reward: identical terms and weights to NN/train.cpp EvaluateRobot ------------------------------------------
static float Reward(const MapBrain& brain, const LoadedTrack& t, const SimConfig& cfg, int generation, int episode,
                    float max_s, bool* crashed = nullptr) {
    std::mt19937 rng(SeedMix(0, 42u + (unsigned)episode * 7919u + (unsigned)generation * 104729u));
    std::mt19937 track_rng(SeedMix(0xABCDu, (unsigned)(generation * 4 + episode)));
    std::vector<Wall> active = PerturbTrack(t.walls, cfg.wall_noise_std_m, track_rng);
    const StraightGuide& guide = t.guide;
    Vec2 sp = Robot::SpawnAxle(cfg, t.spawn, t.spawn_heading);
    float sh = t.spawn_heading;
    if (episode > 0) RandomSpawn(t, cfg, active, track_rng, sp, sh);
    Robot bot;
    bot.brain = brain;
    bot.Reset(sp, sh, cfg.tof_max_range_m);
    bot.SampleHardwareBias(cfg, rng);

    float progress = 0, forward_m = 0, backward_m = 0, action_change = 0, approach = 0, wobble = 0;
    int last_turn_sign = 0, steps_used = 0;
    bool died = false, finished = false;
    const Wall* fin = t.finish.has_finish ? &t.finish.segment : nullptr;
    float prev_a_l = 0, prev_a_r = 0, prev_min = 0;
    const int MAX_STEPS = std::min(cfg.MaxSteps(), (int)(max_s / SIMULATION_DT));
    const float PW = 100.0f, HALF_W = 0.5f * cfg.chassis_width_m;
    const float hs = cfg.heading_sigma_deg * (PI_F / 180.0f);
    // centring weight of THIS track: center_weight_straight on the listed straight tracks (Nov 15), else center_weight
    float cw = cfg.center_weight;
    if (cfg.center_weight_straight >= 0.0f)
        for (const auto& n : cfg.center_straight_tracks) if (n == t.name) { cw = cfg.center_weight_straight; break; }
    float prev_s = guide.At(bot.pos, bot.theta).s;
    for (int step = 0; step < MAX_STEPS; ++step) {
        bot.Step(active, cfg, rng, fin);
        steps_used = step + 1;
        if (!bot.alive) { died = true; break; }
        StraightGuide::Query q = guide.At(bot.pos, bot.theta);
        if (q.ok) {
            float ds = q.s - prev_s;
            prev_s = q.s;
            if (ds > 0) {
                forward_m += ds;
                float p = std::exp(-(q.heading_err * q.heading_err) / (hs * hs));
                float fh = std::max(0.02f, q.half_width - HALF_W);
                float e = q.center_err / (cfg.center_sigma_frac * fh);
                progress += ds * (1.0f + cfg.parallel_weight * p + cw * std::exp(-e * e));
            } else backward_m -= ds;
        }
        float a_l = bot.v_l / bot.brain.hw.max_linear_speed, a_r = bot.v_r / bot.brain.hw.max_linear_speed;
        if (step > 0) {
            float dl = a_l - prev_a_l, dr = a_r - prev_a_r;
            action_change += (dl * dl + dr * dr) * (0.05f / SIMULATION_DT);
        }
        prev_a_l = a_l; prev_a_r = a_r;
        float md = std::min({bot.dists[0], bot.dists[1], bot.dists[2]});
        if (step > 0) {
            float d = (md - prev_min) / SIMULATION_DT, db = cfg.approach_deadband_mps * (0.05f / SIMULATION_DT);
            if (d < -db) { float c = std::min(-d - db, 1.0f); approach += c * c * (SIMULATION_DT / 0.05f); }
        }
        prev_min = md;
        if (bot.state == RobotState::NAVIGATING) {
            float om = (bot.last_eff_v_r - bot.last_eff_v_l) / bot.brain.hw.track_width;
            if (std::abs(om) > cfg.wobble_omega_deadband) {
                int sg = om > 0 ? 1 : -1;
                if (last_turn_sign != 0 && sg != last_turn_sign) wobble += std::min(std::abs(om), 3.0f);
                last_turn_sign = sg;
            }
        } else last_turn_sign = 0;
        if (bot.finished) { finished = true; break; }
    }
    float score = progress * PW - backward_m * PW * (1.0f + cfg.parallel_weight + cw)
                - action_change * cfg.smooth_weight - approach * 2.0f - wobble * cfg.wobble_weight
                - (died ? cfg.crash_penalty : 0.0f);
    if (finished) {
        float rate = progress * PW / (float)steps_used;
        if (rate > 0) score += rate * (float)(MAX_STEPS - steps_used);
        score += cfg.finish_bonus * (1.0f - (float)steps_used / (float)MAX_STEPS);
        float avg_v = forward_m / std::max(1e-3f, steps_used * SIMULATION_DT);
        score += cfg.speed_bonus * std::clamp(avg_v / bot.brain.hw.max_linear_speed, 0.0f, 1.0f);
    }
    if (crashed) *crashed = died;
    return score;
}

static void EsPerturb(const MapBrain& base, unsigned seed, float sigma, int sign, MapBrain& out) {
    out = base;
    std::mt19937 r(seed);
    std::normal_distribution<float> N(0.0f, 1.0f);
    float* w = out.Flat();
    for (int i = 0; i < net::NW; ++i) w[i] += sign * sigma * N(r);
}

static void Es(MapBrain& brain, const std::vector<LoadedTrack>& tracks, const SimConfig& cfg, const Args& a) {
    maptrain::Adam opt;
    auto t0 = std::chrono::steady_clock::now();
    auto ev = Evaluate(brain, tracks, cfg, a.eval_trials, 5000, nullptr, a.max_s);
    EvalResult best = Total(ev);
    std::printf("[ES start] crash %d/%d, finished %d\n", best.crashes, best.n, best.finishes);
    brain.Save(a.out);
    double best_time = best.finishes ? best.time_sum / best.finishes : 1e9;
    int P = a.pairs, M = std::min<int>(a.tracks_per_gen, tracks.size());
    for (int gen = 1; gen <= a.gens && !g_stop; ++gen) {
        if (a.seconds > 0 && std::chrono::steady_clock::now() - t0 > std::chrono::seconds(a.seconds)) break;
        std::mt19937 gr(SeedMix(a.seed, 0xE5u + gen));
        std::vector<int> ti(tracks.size());
        std::iota(ti.begin(), ti.end(), 0);
        std::shuffle(ti.begin(), ti.end(), gr);
        ti.resize(M);
        std::vector<int> epi(M);
        for (int& e : epi) e = (int)(gr() % 4);
        std::vector<float> fit(2 * P, 0.0f);
        std::vector<int> crashes(2 * P, 0);
#pragma omp parallel for schedule(dynamic, 1)
        for (int j = 0; j < 2 * P * M; ++j) {
            int c = j / M, m = j % M;
            MapBrain cand;
            EsPerturb(brain, SeedMix(a.seed ^ 0x77u, gen * 1000 + c / 2), a.sigma, (c % 2) ? -1 : 1, cand);
            bool cr = false;
            float sc = Reward(cand, tracks[ti[m]], cfg, gen + 1000 * (int)a.seed, epi[m], a.max_s, &cr);
#pragma omp atomic
            fit[c] += (sc - (cr ? a.crash_extra : 0.0f)) / M;
            if (cr) {
#pragma omp atomic
                crashes[c] += 1;
            }
        }
        // centred ranks
        std::vector<int> ord(2 * P);
        std::iota(ord.begin(), ord.end(), 0);
        std::sort(ord.begin(), ord.end(), [&](int x, int y) { return fit[x] < fit[y]; });
        std::vector<float> rk(2 * P);
        for (int i = 0; i < 2 * P; ++i) rk[ord[i]] = (float)i / (2 * P - 1) - 0.5f;
        std::vector<float> g(net::NW, 0.0f);
        for (int p = 0; p < P; ++p) {
            std::mt19937 r(SeedMix(a.seed ^ 0x77u, gen * 1000 + p));
            std::normal_distribution<float> N(0.0f, 1.0f);
            float d = rk[2 * p] - rk[2 * p + 1];
            for (int i = 0; i < net::NW; ++i) g[i] += d * N(r);
        }
        const float* w = brain.Flat();
        for (int i = 0; i < net::NW; ++i) g[i] = -g[i] / (2.0f * P * a.sigma) + a.wd * w[i];  // Adam minimises
        opt.Step(brain.Flat(), g.data(), net::NW, a.lr);
        float mf = 0; int mc = 0;
        for (int c = 0; c < 2 * P; ++c) { mf += fit[c] / (2 * P); mc += crashes[c]; }
        auto el = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - t0).count();
        if (gen % a.eval_every == 0 || gen == a.gens) {
            ev = Evaluate(brain, tracks, cfg, a.eval_trials, 5000, nullptr, a.max_s);
            EvalResult t = Total(ev);
            double tt = t.finishes ? t.time_sum / t.finishes : 1e9;
            bool better = t.crashes < best.crashes || (t.crashes == best.crashes && tt < best_time);
            if (a.sel_centre) {  // centring counts: fewer crashes without centring worse, or same crashes and clearly more centred
                double cb = best.c_n ? 1000.0 * best.c_abs / best.c_n : 1e9, ct = t.c_n ? 1000.0 * t.c_abs / t.c_n : 1e9;
                better = (t.crashes < best.crashes && ct <= cb + 0.5) || (t.crashes <= best.crashes && ct < cb - 0.3);
                std::printf("  centre %.2f mm (best %.2f)\n", ct, cb);
            }
            std::printf("[ES gen %d | %llds] mean reward %.0f, crashed %d/%d perturbed episodes | eval crash %d/%d, finished %d, "
                        "mean finish %.2f s%s\n", gen, (long long)el, mf, mc, 2 * P * M, t.crashes, t.n, t.finishes, tt,
                        better ? "  -> saved" : "");
            if (better) { best = t; best_time = tt; brain.Save(a.out); }
        } else if (gen % 5 == 0) {
            std::printf("[ES gen %d | %llds] mean reward %.0f, crashed %d/%d perturbed episodes\n", gen, (long long)el, mf, mc, 2 * P * M);
        }
        std::fflush(stdout);
    }
    std::printf("[ES done] best: crash %d/%d, mean finish %.2f s -> %s\n", best.crashes, best.n, best_time, a.out.c_str());
    brain.Save(a.out + ".last");  // the final weights too: a better-centred model may tie on crashes and lose on time
}

int main(int argc, char** argv) {
    std::signal(SIGINT, OnSig);
    Args a = Parse(argc, argv);
    SimConfig cfg = LoadConfig("sim_config.txt");
    if (a.phase == "gradcheck") return GradCheck(cfg);
    std::vector<LoadedTrack> tracks = LoadTrackSet(TrackNames(cfg, a.tracks));
    std::printf("NN-map: %d weights, %zu tracks, %d threads, control period %.0f ms\n", net::NW, tracks.size(),
                omp_get_max_threads(), SIMULATION_DT * 1000);
    Teacher T;
    if (a.t_ref >= 0) T.tp.ref_x_m = a.t_ref;
    if (a.t_true >= 0) T.tp.true_centre = (int)a.t_true;
    if (a.t_look > 0) T.tp.lookahead_m = a.t_look;
    if (a.t_slow >= 0) T.tp.slow_per_rad = a.t_slow;
    if (a.t_min > 0) T.tp.min_frac = a.t_min;
    if (a.t_kap >= 0) T.tp.slow_per_kappa = a.t_kap;
    if (a.t_plan) {  // planning teacher: the robot model it plans with = this config
        T.tp.plan = 1; T.tp.dt = SIMULATION_DT; T.tp.horizon = a.t_horizon; T.tp.split = a.t_split; T.tp.n_w = a.t_nw;
        T.tp.max_step = cfg.steer_max_step > 0 ? cfg.steer_max_step : 0.03f; T.tp.track_w = cfg.track_width_m;
        T.tp.front = cfg.chassis_front_m > 0 ? cfg.chassis_front_m : 0.6f * cfg.chassis_length_m;
        T.tp.rear = cfg.chassis_rear_m > 0 ? cfg.chassis_rear_m : 0.4f * cfg.chassis_length_m;
        // the wheels stick out past the body (track 0.125 + wheel 0.02 > body 0.14): plan with the wider of the two (16 Nov bug fix)
        T.tp.half_w = std::max(0.5f * cfg.chassis_width_m, 0.5f * (cfg.track_width_m + cfg.wheel_width_m));
        T.tp.centre_worth = a.t_centre;
        T.tp.slow = a.t_slow2; T.tp.tau = a.t_tau; T.tp.use_filter = a.t_filter; T.tp.wheel_cap = a.t_cap;
        if (a.t_halfw > 0) T.tp.half_w = a.t_halfw;
        if (a.t_need >= 0) T.tp.clear_need = a.t_need;  // safety margin the plans must keep (m)
        if (a.t_cworth >= 0) T.tp.clear_worth = a.t_cworth;
        if (a.t_ccap >= 0) T.tp.clear_cap = a.t_ccap;
        std::printf("planning teacher: %d ticks x %.0f ms, %d x %d turn rates x 4 speeds, body +%.3f/-%.3f m, width %.3f m\n",
                    T.tp.horizon, T.tp.dt * 1000, T.tp.n_w, T.tp.n_w, T.tp.front, T.tp.rear, 2 * T.tp.half_w);
    }
    MapBrain brain(cfg, SeedMix(a.seed, 1u));
    if (a.phase == "teacher") {
        PrintEval(Evaluate(brain, tracks, cfg, a.trials, 2000, &T, 240.0f), true);
        return 0;
    }
    if (a.phase == "eval") {
        if (!brain.Load(a.model)) return 2;
        PrintEval(Evaluate(brain, tracks, cfg, a.trials, 2000, nullptr, 240.0f), true);
        return 0;
    }
    if (!a.resume.empty() && a.resume != "none") {
        if (!brain.Load(a.resume)) return 2;
        std::printf("resumed from %s\n", a.resume.c_str());
    }
    if (a.phase == "dagger") {
        std::vector<maptrain::Sample> data;
        data.reserve(a.cap);
        int best_crash = 1 << 30;
        if (!a.resume.empty() && a.resume != "none") {  // the resumed model is the bar: never save a worse one
            EvalResult t0 = Total(Evaluate(brain, tracks, cfg, a.eval_trials, 5000, nullptr, a.max_s));
            best_crash = t0.crashes;
            std::printf("[DAgger start] resumed model: crash %d/%d\n", t0.crashes, t0.n);
            brain.Save(a.out);
        }
        for (int it = 0; it < a.iters && !g_stop; ++it) {
            // From scratch round 0 is all teacher; resuming a trained net, the network drives from the start.
            bool resumed = !a.resume.empty() && a.resume != "none";
            float beta = resumed ? std::pow(0.5f, (float)(it + 1)) : (it == 0 ? 1.0f : std::pow(0.5f, (float)it));
            int cr = 0, ne = 0;
            auto t0 = std::chrono::steady_clock::now();
            Collect(brain, tracks, cfg, T, a, it, beta, data, cr, ne);
            double cs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::printf("[DAgger %d] teacher share %.2f: %d/%d episodes crashed while collecting, %zu samples (%.0f s)\n",
                        it, beta, cr, ne, data.size(), cs);
            std::fflush(stdout);
            Fit(brain, data, a, it);
            auto ev = Evaluate(brain, tracks, cfg, a.eval_trials, 5000, nullptr, a.max_s);
            EvalResult t = Total(ev);
            bool better = t.crashes <= best_crash;
            std::printf("[DAgger %d] network alone: crash %d/%d, finished %d, mean finish %.2f s%s\n", it, t.crashes, t.n,
                        t.finishes, t.finishes ? t.time_sum / t.finishes : 0.0, better ? "  -> saved" : "");
            std::fflush(stdout);
            if (better) { best_crash = t.crashes; brain.Save(a.out); }
            else if (!a.resume.empty() && a.resume != "none") brain.Load(a.out);  // keep refining the best, not a worse net
        }
        return 0;
    }
    if (a.phase == "es") {
        Es(brain, tracks, cfg, a);
        return 0;
    }
    std::fprintf(stderr, "unknown phase %s\n", a.phase.c_str());
    return 2;
}
