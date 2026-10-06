// record: run one episode headless and save it as an interactive replay (a single .html file) in videos/.
//
// The replay plays back the run in any browser: zoom, pan, scrub, change speed, and switch layers on and
// off -- including the walls, so you can watch the robot drive purely on what its sensors reported. Each
// ToF reading is drawn as a coloured dot where it hit; the dots build up into the map the robot "saw".
// A second view places everything at the robot's OWN pose estimate (wheel-encoder dead reckoning), so the
// drift between what happened and what the robot believes is visible.
//
// The episode is the same one the visualizer shows: view_track from sim_config.txt, unperturbed walls,
// rng seed 1234, a freshly sampled hardware bias. Works with whichever controller this folder builds
// (NN, PID or LineFit): the brain type comes from Robot.hpp.
//
//   record [--track NAME] [--model PATH] [--seed N] [--out FILE] [--open]
//   (viz rep on Windows; make replay on Linux)
#include "Types.hpp"
#include "Raycast.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "SimConfig.hpp"
#include <chrono>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace fs = std::filesystem;
using Brain = decltype(Robot::brain);

// ---------------------------------------------------------------- controller-specific extras (optional)
// A brain that keeps its own odometry (LineFit) is shown with ITS estimate; others get one computed here
// from the same encoder model the robot uses. A brain with fitted wall lines (LineFit) gets them recorded.
template <class B, class = void> struct HasOdometry : std::false_type {};
template <class B> struct HasOdometry<B, std::void_t<decltype(std::declval<B>().ox), decltype(std::declval<B>().world_th0)>> : std::true_type {};
template <class B, class = void> struct HasLines : std::false_type {};
template <class B> struct HasLines<B, std::void_t<decltype(std::declval<B>().left_line.ok)>> : std::true_type {};

template <class B, class = void> struct HasWeights : std::false_type {};
template <class B> struct HasWeights<B, std::void_t<decltype(std::declval<B>().w1)>> : std::true_type {};
template <class B, class = void> struct HasGains : std::false_type {};
template <class B> struct HasGains<B, std::void_t<decltype(std::declval<B>().kp)>> : std::true_type {};

static std::string ControllerName() {
    if constexpr (HasLines<Brain>::value) return "LineFit";
    else if constexpr (HasGains<Brain>::value) return "PID";
    else if constexpr (HasWeights<Brain>::value) return "NN";
    else return "controller";
}

// `if constexpr` only skips code inside a template, so the brain-specific reads live in these helpers.
template <class B> bool OwnOdometry(const B& b, float& x, float& y, float& th) {
    if constexpr (HasOdometry<B>::value) { x = b.ox; y = b.oy; th = b.oth; return true; }
    else { (void)b; (void)x; (void)y; (void)th; return false; }
}

static std::string Num(float v);

// LineFit's lines live in its own odometry frame, which drifts. They are written RELATIVE to the robot
// (what matters to it), then placed on each view's pose: the true pose (13 + ...) and the estimate.
template <class B> void WriteLines(std::ostream& o, const B& b, float tx, float ty, float tth,
                                   float ex, float ey, float eth) {
    if constexpr (HasLines<B>::value) {
        for (int view = 0; view < 2; ++view) {
            float px = view ? ex : tx, py = view ? ey : ty, pth = view ? eth : tth;
            for (const auto* L : {&b.left_line, &b.right_line}) {
                if (!L->ok) { o << ",null,null,null,null"; continue; }
                float h = 0.6f * L->spread + 0.3f;
                for (int e = -1; e <= 1; e += 2) {
                    float wx = L->cx + e * L->dx * h - b.ox, wy = L->cy + e * L->dy * h - b.oy;
                    float c = std::cos(-b.oth), s = std::sin(-b.oth);
                    float lx = c * wx - s * wy, ly = s * wx + c * wy;  // in the robot's own frame
                    float C = std::cos(pth), S = std::sin(pth);
                    o << "," << Num(px + C * lx - S * ly) << "," << Num(py + S * lx + C * ly);
                }
            }
        }
    } else { (void)o; (void)b; (void)tx; (void)ty; (void)tth; (void)ex; (void)ey; (void)eth; }
}

static const char* DefaultModels[] = {"best_robot_model.txt", "best_pid_model.txt", "best_linefit_model.txt"};

struct Args {
    std::string track, model, out;
    unsigned seed = 1234;
    bool open = false;
};

static std::string Num(float v) {
    if (!std::isfinite(v)) return "null";
    std::ostringstream o;
    o << std::setprecision(5) << v;
    return o.str();
}

extern const char* kPlayerHtml;

int main(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        std::string k = argv[i];
        auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (k == "--track") a.track = next();
        else if (k == "--model") a.model = next();
        else if (k == "--seed") a.seed = (unsigned)std::stoul(next());
        else if (k == "--out") a.out = next();
        else if (k == "--open") a.open = true;
        else std::cerr << "Warning: unknown argument '" << k << "' ignored.\n";
    }

    SimConfig cfg = LoadConfig("sim_config.txt");
    if (a.track.empty()) a.track = cfg.view_track;
    LoadedTrack t = LoadNamedTrack(a.track);

    Robot bot;
    bot.brain = Brain(cfg);
    bool loaded = false;
    if (!a.model.empty()) {
        loaded = bot.brain.Load(a.model);
    } else {
        for (const char* m : DefaultModels) {
            std::ifstream probe(m);
            if (probe.good() && bot.brain.Load(m)) { a.model = m; loaded = true; break; }
        }
    }
    if (!loaded) std::cout << "Warning: no model loaded, recording the untrained controller.\n";

    std::mt19937 rng(a.seed);
    bot.Reset(t.spawn, t.spawn_heading, cfg.tof_max_range_m);
    bot.SampleHardwareBias(cfg, rng);
    const Wall* finish = t.finish.has_finish ? &t.finish.segment : nullptr;

    // Our own dead reckoning, for brains that keep none. Real encoders count wheel rotation, so they see
    // a weak motor (the per-run wheel scale) but not slip; plus the configured encoder noise, from a
    // separate random stream so the run itself is unchanged.
    std::mt19937 enc_rng(a.seed ^ 0x5eedu);
    float ex = 0.0f, ey = 0.0f, eth = 0.0f, prev_l = 0.0f, prev_r = 0.0f;

    std::ostringstream ticks;
    std::string outcome = "TIMED OUT";
    int steps = 0;
    for (int s = 0; s < cfg.max_episode_steps; ++s) {
        // The ToF readings are taken at the start of Step, before it moves the robot, so the pose they
        // belong to is the one from before the call. Every row records that pose.
        const Vec2 pos = bot.pos;
        const float theta = bot.theta;
        bot.Step(t.walls, cfg, rng, finish);
        steps = s + 1;

        if constexpr (!HasOdometry<Brain>::value) {
            float sl = cfg.encoder_noise_base + cfg.encoder_noise_speed_coeff * std::abs(prev_l);
            float sr = cfg.encoder_noise_base + cfg.encoder_noise_speed_coeff * std::abs(prev_r);
            float el = prev_l * bot.wheel_scale_l, er = prev_r * bot.wheel_scale_r;
            if (sl > 0.0f) { std::normal_distribution<float> n(0.0f, sl); el += n(enc_rng); }
            if (sr > 0.0f) { std::normal_distribution<float> n(0.0f, sr); er += n(enc_rng); }
            float v = 0.5f * (el + er), w = (er - el) / cfg.track_width_m;
            ex += v * std::cos(eth) * SIMULATION_DT;
            ey += v * std::sin(eth) * SIMULATION_DT;
            eth += w * SIMULATION_DT;
            prev_l = bot.v_l;
            prev_r = bot.v_r;
        }
        // Estimate pose in the WORLD frame (odometry frame anchored at the spawn pose).
        float ox, oy, oth;
        if (!OwnOdometry(bot.brain, ox, oy, oth)) { ox = ex; oy = ey; oth = eth; }
        float c0 = std::cos(t.spawn_heading), s0 = std::sin(t.spawn_heading);
        float wx = t.spawn.x + c0 * ox - s0 * oy, wy = t.spawn.y + s0 * ox + c0 * oy, wth = t.spawn_heading + oth;

        ticks << (s ? "," : "") << "[" << Num(s * SIMULATION_DT) << "," << Num(pos.x) << "," << Num(pos.y) << ","
              << Num(theta) << "," << Num(wx) << "," << Num(wy) << "," << Num(wth) << "," << Num(bot.v_l) << ","
              << Num(bot.v_r) << "," << (int)bot.state;
        for (int i = 0; i < 3; ++i) ticks << "," << Num(bot.dists[i]);
        // Hit points: true pose with this robot's real (biased) sensor angles, and estimated pose with the
        // nominal angles the robot believes in. A reading at max range is no return: no point.
        for (int view = 0; view < 2; ++view) {
            float px = view ? wx : pos.x, py = view ? wy : pos.y, pth = view ? wth : theta;
            for (int i = 0; i < 3; ++i) {
                const SensorMount& m = cfg.sensors[i];
                float sx = px + std::cos(pth) * m.x_m - std::sin(pth) * m.y_m;
                float sy = py + std::sin(pth) * m.x_m + std::cos(pth) * m.y_m;
                float ang = pth + (m.angle_deg + (view ? 0.0f : bot.sensor_angle_bias_deg[i])) * (PI_F / 180.0f);
                bool hit = bot.dists[i] < cfg.tof_max_range_m - 0.01f;
                ticks << "," << (hit ? Num(sx + std::cos(ang) * bot.dists[i]) : "null") << ","
                      << (hit ? Num(sy + std::sin(ang) * bot.dists[i]) : "null");
            }
        }
        WriteLines(ticks, bot.brain, pos.x, pos.y, theta, wx, wy, wth);
        ticks << "]";

        if (!bot.alive) { outcome = "CRASHED"; break; }
        if (bot.finished) { outcome = "FINISHED"; break; }
    }

    // ------------------------------------------------------------------------------------------ output
    std::string controller = ControllerName();
    std::time_t now = std::time(nullptr);
    char stamp[32];
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d_%H-%M-%S", std::localtime(&now));
    if (a.out.empty()) {
        fs::create_directories("videos");
        a.out = "videos/" + a.track + "_" + stamp + ".html";
    }

    std::ostringstream data;
    data << "{\"meta\":{\"track\":\"" << a.track << "\",\"model\":\"" << a.model << "\",\"controller\":\""
         << controller << "\",\"seed\":" << a.seed << ",\"outcome\":\"" << outcome << "\",\"steps\":" << steps
         << ",\"dt\":" << Num(SIMULATION_DT) << ",\"recorded\":\"" << stamp << "\",\"estimate_is_own\":"
         << (HasOdometry<Brain>::value ? "true" : "false") << ",\"has_lines\":" << (HasLines<Brain>::value ? "true" : "false") << "},";
    data << "\"robot\":{\"chassis_length\":" << Num(cfg.chassis_length_m) << ",\"chassis_width\":" << Num(cfg.chassis_width_m)
         << ",\"track_width\":" << Num(cfg.track_width_m) << ",\"wheel_length\":" << Num(cfg.wheel_length_m)
         << ",\"wheel_width\":" << Num(cfg.wheel_width_m) << ",\"wheel_offset\":" << Num(cfg.wheel_offset_from_center_m)
         << ",\"max_range\":" << Num(cfg.tof_max_range_m) << ",\"sensor_angles\":[" << Num(cfg.sensors[0].angle_deg) << ","
         << Num(cfg.sensors[1].angle_deg) << "," << Num(cfg.sensors[2].angle_deg) << "]},";
    data << "\"walls\":[";
    for (size_t i = 0; i < t.walls.size(); ++i) {
        const Wall& w = t.walls[i];
        data << (i ? "," : "") << "[" << Num(w.p1.x) << "," << Num(w.p1.y) << "," << Num(w.p2.x) << "," << Num(w.p2.y) << "]";
    }
    data << "],\"finish\":";
    if (finish) data << "[" << Num(finish->p1.x) << "," << Num(finish->p1.y) << "," << Num(finish->p2.x) << "," << Num(finish->p2.y) << "]";
    else data << "null";
    data << ",\"ticks\":[" << ticks.str() << "]}";

    std::string html = kPlayerHtml;
    const std::string marker = "/*__REPLAY_DATA__*/null";
    size_t at = html.find(marker);
    html.replace(at, marker.size(), data.str());
    std::string title = a.track + " - " + controller + " - " + outcome;
    const std::string tmark = "__TITLE__";
    for (size_t p; (p = html.find(tmark)) != std::string::npos;) html.replace(p, tmark.size(), title);

    std::ofstream f(a.out, std::ios::binary);
    f << html;
    f.close();
    std::cout << "Recorded " << steps << " steps (" << outcome << ") on " << a.track << " -> " << a.out << "\n";
    if (a.open) {
#ifdef _WIN32
        std::string cmd = "start \"\" \"" + fs::absolute(a.out).string() + "\"";
#elif defined(__APPLE__)
        std::string cmd = "open \"" + a.out + "\"";
#else
        std::string cmd = "xdg-open \"" + a.out + "\" >/dev/null 2>&1 &";
#endif
        if (std::system(cmd.c_str()) != 0) std::cout << "Open it in a browser: " << a.out << "\n";
    }
    return 0;
}

#include "replay_player.inc"
