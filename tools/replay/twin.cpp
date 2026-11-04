// twin.cpp - the simulated twin of a real run: a straight corridor of the given width, the robot starting at the
// given pose, the folder's trained model and config. Writes the SAME columns as the firmware run log (run_log.h
// RUN_HEADER) plus the true pose, so tools/analyze_run.py can put the real and the simulated run side by side
// (and so the analysis pipeline can be tested on a log whose answer is known).
//
//   (built per controller folder by tools/analyze_run.py)
//   twin --width 0.22 --heading-deg 12 --offset-m 0.01 --length 3 --noise 1 --seed 1 --out twin.csv
#include "Robot.hpp"
#include "Track.hpp"
#include <cstdio>
#include <cstring>
#include <string>

#if defined(CTRL_NN)
static const char* MODEL = "best_robot_model.txt"; static const int MODE = 1;
#elif defined(CTRL_PID)
static const char* MODEL = "best_pid_model.txt"; static const int MODE = 2;
#elif defined(CTRL_LINEFIT)
static const char* MODEL = "best_linefit_model.txt"; static const int MODE = 3;
#else
#error define CTRL_NN, CTRL_PID or CTRL_LINEFIT
#endif

int main(int argc, char** argv) {
    float W = 0.22f, head = 0.0f, off = 0.0f, L = 3.0f, noise = 1.0f, max_s = 60.0f;
    int seed = 1; std::string out = "twin.csv", model = MODEL;
    for (int i = 1; i + 1 < argc; i += 2) {
        std::string k = argv[i]; const char* v = argv[i + 1];
        if (k == "--width") W = atof(v); else if (k == "--heading-deg") head = atof(v); else if (k == "--offset-m") off = atof(v);
        else if (k == "--length") L = atof(v); else if (k == "--noise") noise = atof(v); else if (k == "--seed") seed = atoi(v);
        else if (k == "--out") out = v; else if (k == "--model") model = v; else if (k == "--max-s") max_s = atof(v);
    }
    SimConfig cfg = LoadConfig("sim_config.txt");
    cfg.tof_noise_std_m *= noise; cfg.tof_dropout_rate *= noise; cfg.wall_noise_std_m *= noise; cfg.wheel_slip_coefficient *= noise;
    cfg.sensor_angle_bias_std_deg *= noise; cfg.wheel_scale_bias_std *= noise; cfg.max_speed_bias_std *= noise;
    std::vector<Wall> walls = {{{-0.1f, W / 2}, {L, W / 2}}, {{-0.1f, -W / 2}, {L, -W / 2}}, {{-0.1f, -W / 2}, {-0.1f, W / 2}}};
    Wall finish{{L - 0.15f, -W / 2}, {L - 0.15f, W / 2}};
    std::mt19937 rng(seed);
    auto active = PerturbTrack(walls, cfg.wall_noise_std_m, rng);
    Robot bot;
    bot.brain = decltype(bot.brain)(cfg);
    if (!bot.brain.Load(model)) { std::fprintf(stderr, "cannot load %s\n", model.c_str()); return 2; }
    bot.Reset({0.20f, off}, head * PI_F / 180.0f, cfg.tof_max_range_m);
    bot.SampleHardwareBias(cfg, rng);
    FILE* f = std::fopen(out.c_str(), "w");
    std::fprintf(f, "t_ms,run,mode,state,tof_r_mm,tof_f_mm,tof_l_mm,st_r,st_f,st_l,fresh,in_r_m,in_f_m,in_l_m,enc_l_in,enc_r_in,dt_s,"
                    "out_l,out_r,speed_scale,cmd_l,cmd_r,vel_l,vel_r,pwm_l,pwm_r,c0,c1,c2,c3,age_r_ms,age_f_ms,age_l_ms,odo_x,odo_y,odo_th,"
                    "true_x,true_y,true_th,crashed\n");
    const char* end = "timeout";
    int s = 0;
    for (; s < (int)(max_s / SIMULATION_DT); ++s) {
        Vec2 p0 = bot.pos; float th0 = bot.theta;
        bot.Step(active, cfg, rng, &finish);
        float sc = cfg.speed_scale;
        int pwm[2] = {0, 0};
        if (cfg.wheel_model == 1) { pwm[0] = bot.drive.pwm[0]; pwm[1] = bot.drive.pwm[1]; }
        std::fprintf(f, "%.3f,1,%d,%d,%d,%d,%d,0,0,0,7,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.4g,%.5f,%.5f,%.5f,%.5f,%d,%d,0,0,0,0,0,0,0,0,0,0,"
                        "%.4f,%.4f,%.4f,%d\n",
                     s * SIMULATION_DT * 1000.0f, MODE, (int)bot.state, (int)(bot.raw_dists[0] * 1000), (int)(bot.raw_dists[1] * 1000),
                     (int)(bot.raw_dists[2] * 1000), bot.raw_dists[0], bot.raw_dists[1], bot.raw_dists[2], bot.enc_l, bot.enc_r,
                     SIMULATION_DT, bot.v_l, bot.v_r, sc, bot.v_l * sc, bot.v_r * sc, bot.enc_l, bot.enc_r, pwm[0], pwm[1],
                     p0.x, p0.y, th0, bot.alive ? 0 : 1);
        if (!bot.alive) { end = "CRASH"; break; }  // (the sim returns before the controller on a crash tick)
        if (bot.finished) { end = "finished"; break; }
    }
    std::fclose(f);
    std::printf("TWIN %s: width %.3f m, start heading %+.1f deg offset %+.3f m: %s after %.1f s\n", MODEL, W, head, off, end,
                (s + 1) * SIMULATION_DT);
    return 0;
}
