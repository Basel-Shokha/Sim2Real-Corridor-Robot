#pragma once
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

struct SensorMount {
    float x_m{0.0f};
    float y_m{0.0f};
    float angle_deg{0.0f};
};

struct SimConfig {
    float track_width_m = 0.120f;
    float wheel_radius_m = 0.032f;
    float max_linear_speed_mps = 0.45f;
    float side_angle_min_deg = 20.0f;
    float side_angle_max_deg = 90.0f;
    float side_angle_start_deg = 45.0f;
    // Tracks: train_tracks (train/benchmark, comma-separated) and view_track (visualizer).
    // Resolved in LoadConfig; never empty afterwards.
    std::vector<std::string> train_tracks;
    std::string view_track;

    // Detailed Physical Geometry & Mounts
    float chassis_length_m = 0.10f;
    float chassis_width_m = 0.08f;
    float wheel_offset_from_center_m = 0.03f;
    float wheel_length_m = 0.04f;
    float wheel_width_m = 0.015f;
    float chassis_collision_radius_m = 0.065f;
    SensorMount sensors[3] = {
        {0.0f, 0.0f, -45.0f}, // Sensor 0: Left
        {0.0f, 0.0f,   0.0f}, // Sensor 1: Center
        {0.0f, 0.0f,  45.0f}  // Sensor 2: Right
    };

    // Noise & Physics
    float tof_max_range_m = 4.0f;
    float tof_noise_std_m = 0.008f;
    float tof_noise_pct_of_range = 0.01f; // fraction of measured distance (0.01 = 1%)
    float tof_dropout_rate = 0.02f;
    float wheel_slip_coefficient = 0.02f;
    float encoder_noise_base = 0.005f;
    float encoder_noise_speed_coeff = 0.02f;
    float tof_glitch_threshold_m = 0.3f;
    // How many consecutive rejected-high readings before the filter gives up and accepts reality.
    // Without this the filter latches forever at a real opening (corridor end, side branch) and
    // reports the old short distance until something comes closer again.
    int tof_glitch_max_hold_steps = 3;
    float wall_noise_std_m = 0.010f;
    float approach_deadband_mps = 0.25f;  // m/s; noise floor, roughly tof_noise_std_m*1.41/SIMULATION_DT
    float centering_deadband_lo = 0.06f;  // meters; below this, reward squared
    float centering_deadband_hi = 0.07f;  // meters; above this, penalize squared
    float centering_weight = 3.0f;        // weight applied to centering_score
    float finish_bonus = 500.0f;          // reward for reaching the finish line (scaled by time remaining)
    // Per-run systematic hardware error, drawn once per episode and constant for the whole run.
    // This is the sim-to-real gap the per-tick noise above does not model: real hardware fails with
    // biases, not with zero-mean jitter. 0 disables, which is the default so existing runs are
    // unchanged. Suggested starting values: 2.0 / 0.02 / 0.05.
    float sensor_angle_bias_std_deg = 0.0f;  // ToF glued on a few degrees off, per sensor
    float wheel_scale_bias_std = 0.0f;       // left/right wheel+motor mismatch, as a fraction
    float max_speed_bias_std = 0.0f;         // pack-to-pack battery variation, as a fraction
    int max_episode_steps = 800;          // episode length cap for training and benchmarking.
                                          // Seconds = max_episode_steps * SIMULATION_DT (800 = 40 s).
                                          // A track the robot cannot finish inside this always reads
                                          // out-of-steps: grand_tour needs ~3400.
};

// Splits "a, b,c" into {"a","b","c"} (whitespace trimmed, empty entries dropped).
inline std::vector<std::string> SplitTrackList(const std::string& text) {
    std::vector<std::string> out;
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, ',')) {
        size_t b = item.find_first_not_of(" \t\r");
        size_t e = item.find_last_not_of(" \t\r");
        if (b != std::string::npos) out.push_back(item.substr(b, e - b + 1));
    }
    return out;
}

// Display/file label for a set of tracks: the name for one track, "multi_<N>" otherwise.
inline std::string TrackSetLabel(const std::vector<std::string>& tracks) {
    return tracks.size() == 1 ? tracks[0] : "multi_" + std::to_string(tracks.size());
}

inline SimConfig LoadConfig(const std::string& path) {
    SimConfig config;
    std::string legacy_track_name;  // old single "track_name" key: sets both lists unless they are given explicitly
    bool has_train_key = false, has_view_key = false;
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Warning: " << path << " not found, using defaults.\n";
    } else {
        std::string line;
        bool first_line = true;
        while (std::getline(file, line)) {
            if (first_line && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
            first_line = false;
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string key;
            ss >> key;
            if (key == "track_width_m") ss >> config.track_width_m;
            else if (key == "wheel_radius_m") ss >> config.wheel_radius_m;
            else if (key == "max_linear_speed_mps") ss >> config.max_linear_speed_mps;
            else if (key == "side_angle_min_deg") ss >> config.side_angle_min_deg;
            else if (key == "side_angle_max_deg") ss >> config.side_angle_max_deg;
            else if (key == "side_angle_start_deg") ss >> config.side_angle_start_deg;
            else if (key == "track_name") ss >> legacy_track_name;
            else if (key == "train_tracks") {
                std::string rest;
                std::getline(ss, rest);
                config.train_tracks = SplitTrackList(rest);
                has_train_key = true;
            }
            else if (key == "view_track") { ss >> config.view_track; has_view_key = true; }
            else if (key == "chassis_length_m") ss >> config.chassis_length_m;
            else if (key == "chassis_width_m") ss >> config.chassis_width_m;
            else if (key == "wheel_offset_from_center_m") ss >> config.wheel_offset_from_center_m;
            else if (key == "wheel_length_m") ss >> config.wheel_length_m;
            else if (key == "wheel_width_m") ss >> config.wheel_width_m;
            else if (key == "chassis_collision_radius_m") ss >> config.chassis_collision_radius_m;
            else if (key == "sensor_0_pose") ss >> config.sensors[0].x_m >> config.sensors[0].y_m >> config.sensors[0].angle_deg;
            else if (key == "sensor_1_pose") ss >> config.sensors[1].x_m >> config.sensors[1].y_m >> config.sensors[1].angle_deg;
            else if (key == "sensor_2_pose") ss >> config.sensors[2].x_m >> config.sensors[2].y_m >> config.sensors[2].angle_deg;
        }
    }

    if (!has_train_key && !legacy_track_name.empty()) config.train_tracks = {legacy_track_name};
    if (!has_view_key && !legacy_track_name.empty()) config.view_track = legacy_track_name;
    if (config.train_tracks.empty()) config.train_tracks = {config.view_track.empty() ? "benchmark" : config.view_track};
    if (config.view_track.empty()) config.view_track = config.train_tracks[0];

    std::ifstream err_file("error_params.txt");
    if (!err_file.is_open()) {
        std::cout << "Warning: error_params.txt not found, using defaults.\n";
    } else {
        std::string line;
        bool first_line = true;
        while (std::getline(err_file, line)) {
            if (first_line && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
            first_line = false;
            if (line.empty() || line[0] == '#') continue;
            std::stringstream ss(line);
            std::string key;
            ss >> key;
            if (key == "tof_max_range_m") ss >> config.tof_max_range_m;
            else if (key == "tof_noise_std_m") ss >> config.tof_noise_std_m;
            else if (key == "tof_noise_pct_of_range") ss >> config.tof_noise_pct_of_range;
            else if (key == "tof_dropout_rate") ss >> config.tof_dropout_rate;
            else if (key == "wheel_slip_coefficient") ss >> config.wheel_slip_coefficient;
            else if (key == "encoder_noise_base") ss >> config.encoder_noise_base;
            else if (key == "encoder_noise_speed_coeff") ss >> config.encoder_noise_speed_coeff;
            else if (key == "tof_glitch_threshold_m") ss >> config.tof_glitch_threshold_m;
            else if (key == "tof_glitch_max_hold_steps") ss >> config.tof_glitch_max_hold_steps;
            else if (key == "wall_noise_std_m") ss >> config.wall_noise_std_m;
            else if (key == "approach_deadband_mps") ss >> config.approach_deadband_mps;
            else if (key == "centering_deadband_lo") ss >> config.centering_deadband_lo;
            else if (key == "centering_deadband_hi") ss >> config.centering_deadband_hi;
            else if (key == "centering_weight") ss >> config.centering_weight;
            else if (key == "finish_bonus") ss >> config.finish_bonus;
            else if (key == "max_episode_steps") ss >> config.max_episode_steps;
            else if (key == "sensor_angle_bias_std_deg") ss >> config.sensor_angle_bias_std_deg;
            else if (key == "wheel_scale_bias_std") ss >> config.wheel_scale_bias_std;
            else if (key == "max_speed_bias_std") ss >> config.max_speed_bias_std;
        }
    }
    return config;
}