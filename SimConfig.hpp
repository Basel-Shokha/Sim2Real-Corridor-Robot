#pragma once
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>

struct SimConfig {
    float track_width_m = 0.120f;
    float wheel_radius_m = 0.032f;
    float max_linear_speed_mps = 0.45f;
    float side_angle_min_deg = 35.0f;
    float side_angle_max_deg = 75.0f;
    float side_angle_start_deg = 45.0f;
    std::string track_name = "benchmark";
};

inline SimConfig LoadConfig(const std::string& path) {
    SimConfig config;
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Warning: " << path << " not found, using defaults.\n";
        return config;
    }
    std::string line;
    while (std::getline(file, line)) {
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
        else if (key == "track_name") ss >> config.track_name;
    }
    std::cout << "Loaded configuration:\n"
              << "  track_width_m: " << config.track_width_m << "\n"
              << "  wheel_radius_m: " << config.wheel_radius_m << "\n"
              << "  max_linear_speed_mps: " << config.max_linear_speed_mps << "\n"
              << "  side_angle_min_deg: " << config.side_angle_min_deg << "\n"
              << "  side_angle_max_deg: " << config.side_angle_max_deg << "\n"
              << "  side_angle_start_deg: " << config.side_angle_start_deg << "\n"
              << "  track_name: " << config.track_name << "\n";
    return config;
}
