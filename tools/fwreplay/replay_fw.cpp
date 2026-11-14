// replay_fw.cpp - feeds REAL robot run logs (firmware run log CSV) into a firmware folder's decision logic, configured
// exactly as that firmware configures itself at boot (its params.h defaults + its own applyParams(), copied out of the
// .ino by run.sh), and compares every tick with what the robot really commanded (out_l / out_r / state).
// Built and run by tools/fwreplay/run.sh FIRMWARE_FOLDER LOG.csv [...].  0 differences = this firmware would have
// driven those runs exactly like the robot did.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "config.h"
#include "model_defaults.h"
#include "params.h"
#include "controllers.h"
#ifdef HAVE_NNMAP
#include "nnmap_model.h"
#endif
using fw::Mode;
static Params P;
static fw::NnCtrl g_nn;
static fw::PidCtrl g_pid;
static fw::LineFitCtrl g_lf;
#ifdef HAVE_NNMAP
static fw::MapCtrl g_map;
#endif
static fw::RobotLogic g_logic;
#include "apply.inc"  // static void applyParams() { ... }  (verbatim from the firmware's .ino)

static std::vector<std::string> split(const char* l) {
    std::vector<std::string> v; std::string c;
    for (const char* q = l; *q && *q != '\n' && *q != '\r'; ++q) { if (*q == ',') { v.push_back(c); c.clear(); } else c += *q; }
    v.push_back(c); return v;
}

int main(int argc, char** argv) {
    ParamsSetDefaults(P);
    g_nn.SetFlat(DEF_NN_WEIGHTS);
    g_logic.nn = &g_nn; g_logic.pid = &g_pid; g_logic.lf = &g_lf;
#ifdef HAVE_NNMAP
    g_logic.nnm = &g_map; g_map.SetFlat(NNMAP_WEIGHTS);
#endif
    applyParams();
    int bad_total = 0;
    for (int fi = 1; fi < argc; ++fi) {
        FILE* f = std::fopen(argv[fi], "r");
        if (!f) { std::printf("cannot open %s\n", argv[fi]); return 2; }
        char line[8192];
        if (!std::fgets(line, sizeof line, f)) continue;
        auto hdr = split(line);
        auto col = [&](const char* n) { for (size_t i = 0; i < hdr.size(); ++i) if (hdr[i] == n) return (int)i; return -1; };
        int cr = col("in_r_m"), cf = col("in_f_m"), cl = col("in_l_m"), el = col("enc_l_in"), er = col("enc_r_in"), cdt = col("dt_s");
        int ol = col("out_l"), orr = col("out_r"), cs = col("state"), cm = col("mode"), crun = col("run");
        if (cr < 0 || el < 0 || cdt < 0 || ol < 0 || cm < 0) { std::printf("%s: not a firmware run log\n", argv[fi]); continue; }
        long n = 0, bad = 0, other = 0; int last_run = -1, last_mode = -1; double maxd = 0; int modes[8] = {0};
        while (std::fgets(line, sizeof line, f)) {
            auto v = split(line);
            if (v.size() < hdr.size()) continue;
            int mode = std::atoi(v[cm].c_str()), run = crun >= 0 ? std::atoi(v[crun].c_str()) : 0;
            if (mode != 1 && mode != 2 && mode != 3) { ++other; continue; }  // NN / PID / LineFit only
            if (run != last_run || mode != last_mode) { g_logic.mode = (Mode)mode; g_logic.Reset(); last_run = run; last_mode = mode; }
            float raw[3] = {std::strtof(v[cr].c_str(), nullptr), std::strtof(v[cf].c_str(), nullptr), std::strtof(v[cl].c_str(), nullptr)};
            g_logic.Step(raw, std::strtof(v[el].c_str(), nullptr), std::strtof(v[er].c_str(), nullptr), std::strtof(v[cdt].c_str(), nullptr));
            double d = std::fmax(std::fabs(g_logic.v_l - std::strtod(v[ol].c_str(), nullptr)), std::fabs(g_logic.v_r - std::strtod(v[orr].c_str(), nullptr)));
            bool ok = d < 1e-6 && (cs < 0 || std::atoi(v[cs].c_str()) == (int)g_logic.state);
            if (!ok && (bad < 3 || getenv("FWREPLAY_ALL"))) std::printf("  differs: run %d mode %d tick %ld: robot %s %s, firmware %.9g %.9g\n", run, mode, n, v[ol].c_str(), v[orr].c_str(), g_logic.v_l, g_logic.v_r);
            bad += !ok; ++n; ++modes[mode]; maxd = std::fmax(maxd, d);
        }
        std::fclose(f);
        std::printf("%s: %ld ticks (NN %d, PID %d, LineFit %d), %ld differ (max |dv| %.3g m/s), %ld other-mode rows -> %s\n",
                    argv[fi], n, modes[1], modes[2], modes[3], bad, maxd, other, bad ? "DIFFERENT" : "IDENTICAL");
        bad_total += bad;
    }
    return bad_total ? 1 : 0;
}
