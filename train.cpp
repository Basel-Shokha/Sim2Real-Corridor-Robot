#include "Types.hpp"
#include "Raycast.hpp"
#include "Brain.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "SimConfig.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <unordered_set>
#include <chrono>

struct Candidate {
    NeuralBrain brain;
    float fitness = 0.0f;
};

inline uint64_t PosToGridKey(float x, float y) {
    const float CELL_SIZE = 0.15f;
    int32_t gx = static_cast<int32_t>(std::floor(x / CELL_SIZE));
    int32_t gy = static_cast<int32_t>(std::floor(y / CELL_SIZE));
    return (static_cast<uint64_t>(gx) << 32) | static_cast<uint32_t>(gy);
}

float EvaluateRobot(NeuralBrain& brain, const std::vector<Wall>& track, const Vec2& spawn_pos, float spawn_heading, const SimConfig& cfg, int generation) {
    std::mt19937 rng(42);
    std::mt19937 track_rng(generation);
    std::vector<Wall> active_track = PerturbTrack(track, cfg.wall_noise_std_m, track_rng);

    Robot bot;
    bot.brain = brain;
    bot.Reset(spawn_pos, spawn_heading, cfg.tof_max_range_m);

    float score = 0.0f;
    std::unordered_set<uint64_t> visited_cells;
    visited_cells.reserve(500);

    const int MAX_STEPS = 800;
    int ticks_on_old_ground = 0;

    for (int step = 0; step < MAX_STEPS; ++step) {
        bot.Step(active_track, cfg, rng);

        if (!bot.alive) {
            score -= 150.0f;
            break;
        }

        if (bot.performed_scan) {
            float distance_cushion = bot.scan_trigger_dist - 0.065f;
            if (distance_cushion > 0.055f) { 
                float premature_error = distance_cushion - 0.055f;
                score -= premature_error * 80.0f;
            } else {
                score += 5.0f;
            }
            bot.performed_scan = false;
        }

        uint64_t cell_key = PosToGridKey(bot.pos.x, bot.pos.y);
        auto insert_res = visited_cells.insert(cell_key);

        if (insert_res.second) {
            score += 50.0f;
            ticks_on_old_ground = 0;
        } else {
            ticks_on_old_ground++;
        }

        if (ticks_on_old_ground > 35) {
            score -= 100.0f;
            break;
        }

        float d_l = bot.dists[0];
        float d_c = bot.dists[1];
        float d_r = bot.dists[2];
        float forward_v = (bot.v_l + bot.v_r) * 0.5f;

        float corridor_span = d_l + d_r;
        float target_v = 0.45f;

        if (corridor_span < 0.50f || d_c < 0.45f) {
            float clearance_factor = std::min(corridor_span / 0.50f, d_c / 0.45f);
            target_v = 0.15f + 0.30f * std::max(0.0f, clearance_factor);
        }

        if (forward_v > 0.0f) {
            float speed_error = std::abs(forward_v - target_v);
            score += (1.0f - (speed_error / 0.45f)) * 0.8f;
        } else {
            score -= 3.0f;
        }

        if (d_c < 0.40f) {
            float room_diff = d_l - d_r;
            float omega = (bot.v_r - bot.v_l) / bot.brain.hw.track_width;
            if ((room_diff > 0.05f && omega > 0.0f) || (room_diff < -0.05f && omega < 0.0f)) {
                score += std::abs(omega) * 0.8f;
            }
        } else {
            if (d_l < 0.70f && d_r < 0.70f) {
                float total_span = d_l + d_r + 1e-4f;
                float balance = 1.0f - (std::abs(d_l - d_r) / total_span);
                score += balance * 0.5f;
            }
        }

        float wheel_activity = std::abs(bot.v_l) + std::abs(bot.v_r);
        if (wheel_activity < 0.03f) {
            score -= 5.0f;
        }
    }

    return score;
}

int main() {
    SimConfig config = LoadConfig("sim_config.txt");
    Vec2 spawn_pos;
    float spawn_heading = 0.0f;
    auto track = GenerateTrack(config.track_name, spawn_pos, spawn_heading);

    std::cout << "=================================================================\n";
    std::cout << "AUTONOMOUS TOF ROBOT - HYBRID SCAN & ADAPTIVE SPEED TRAINER\n";
    std::cout << "=================================================================\n";

    const int POP_SIZE = 64;
    std::vector<Candidate> pop(POP_SIZE);

    NeuralBrain base_brain(config);
    bool resumed = base_brain.Load("best_robot_model.txt");

    if (resumed) {
        std::cout << "Resumed from checkpoint: best_robot_model.txt\n";
        pop[0].brain = base_brain;
        #pragma omp parallel for
        for (int i = 1; i < POP_SIZE; ++i) {
            std::mt19937 init_rng(1000 + i);
            pop[i].brain = base_brain;
            pop[i].brain.Mutate(init_rng);
        }
    } else {
        std::cout << "No checkpoint found. Initializing random population.\n";
        for (int i = 0; i < POP_SIZE; ++i) {
            pop[i].brain = NeuralBrain(config, 1000 + i);
        }
    }

    auto start_time = std::chrono::steady_clock::now();
    int gen = 0;

    while (true) {
        gen++;

        #pragma omp parallel for
        for (int i = 0; i < POP_SIZE; ++i) {
            pop[i].fitness = EvaluateRobot(pop[i].brain, track, spawn_pos, spawn_heading, config, gen);
        }

        std::sort(pop.begin(), pop.end(), [](const Candidate& a, const Candidate& b) {
            return a.fitness > b.fitness;
        });

        float avg_fitness = 0.0f;
        for (const auto& cand : pop) {
            avg_fitness += cand.fitness;
        }
        avg_fitness /= POP_SIZE;

        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - start_time).count();

        {
            bool exists = false;
            {
                std::ifstream check("training_log.csv");
                if (check.good()) exists = true;
            }
            std::ofstream log_file("training_log.csv", std::ios::app);
            if (!exists) {
                log_file << "gen,best_fitness,avg_fitness,elapsed_s\n";
            }
            log_file << gen << "," << pop[0].fitness << "," << avg_fitness << "," << elapsed << "\n";
        }

        pop[0].brain.Save("best_robot_model.txt");

        if (gen % 25 == 0) {
            std::cout << "[Gen " << gen << " | " << elapsed << "s] Best Fitness: " 
                      << pop[0].fitness << "\n";
        }

        Candidate elite = pop[0];
        for (int i = 1; i < POP_SIZE; ++i) {
            std::mt19937 mutate_rng(gen * 100 + i);
            pop[i].brain = elite.brain;
            pop[i].brain.Mutate(mutate_rng);
        }
    }

    return 0;
}
