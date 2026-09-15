#include "Types.hpp"
#include "Raycast.hpp"
#include "Brain.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "SimConfig.hpp"
#include "GraphExportHelper.hpp"
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <unordered_map>
#include <deque>
#include <chrono>
#include <csignal>
#include <atomic>
#include "xlsxwriter.h"

struct Candidate {
    NeuralBrain brain;
    float fitness = 0.0f;
};

struct GenMetric {
    int gen;
    float best_fitness;
    float avg_fitness;
    long long elapsed_s;
};

static std::vector<GenMetric> g_training_metrics;
static std::string g_export_xlsx_path;
static std::atomic<bool> g_stop_requested(false);

void SignalHandler(int signum) {
    (void)signum;
    g_stop_requested = true;
}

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
    std::unordered_map<uint64_t, int> visited_cells;  // cell key -> step of last visit
    visited_cells.reserve(500);
    std::deque<Vec2> recent_positions;  // last 40 ticks (2 s) for spin-in-place detection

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
        auto cell_it = visited_cells.find(cell_key);

        if (cell_it == visited_cells.end()) {
            score += 50.0f;
            ticks_on_old_ground = 0;
            visited_cells.emplace(cell_key, step);
        } else {
            ticks_on_old_ground++;
            // Recent revisits (backtracking) cost up to 25; revisits after 5 s (laps) are free.
            int ticks_since_last_visit = step - cell_it->second;
            if (ticks_since_last_visit < 100) {
                score -= 25.0f * (1.0f - ticks_since_last_visit / 100.0f);
            }
            cell_it->second = step;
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
        }

        if (d_l < 0.70f && d_r < 0.70f) {
            float total_span = d_l + d_r + 1e-4f;
            float balance = 1.0f - (std::abs(d_l - d_r) / total_span);
            score += balance * 1.5f;
        }

        float wheel_activity = std::abs(bot.v_l) + std::abs(bot.v_r);
        if (wheel_activity < 0.03f) {
            score -= 5.0f;
        }

        recent_positions.push_back(bot.pos);
        if (recent_positions.size() > 40) recent_positions.pop_front();
        // Spinning in place: motors busy but no net progress over 2 s. Scan recovery pivots legitimately.
        if (recent_positions.size() == 40 && bot.state == RobotState::NAVIGATING) {
            const Vec2& past = recent_positions.front();
            float net_disp = std::hypot(bot.pos.x - past.x, bot.pos.y - past.y);
            if (net_disp < 0.10f && wheel_activity > 0.03f) {
                score -= 15.0f;
            }
        }
    }

    return score;
}

void WriteTrainingXlsx(const std::string& filepath, const std::vector<GenMetric>& metrics) {
    if (metrics.empty()) return;

    lxw_workbook* workbook = workbook_new(filepath.c_str());
    if (!workbook) {
        std::cerr << "[GraphExport] Error: Failed to create workbook at " << filepath << "\n";
        return;
    }

    lxw_worksheet* worksheet = workbook_add_worksheet(workbook, "Convergence");
    
    lxw_format* header_fmt = workbook_add_format(workbook);
    format_set_bold(header_fmt);

    worksheet_write_string(worksheet, 0, 0, "Generation", header_fmt);
    worksheet_write_string(worksheet, 0, 1, "Best Fitness", header_fmt);
    worksheet_write_string(worksheet, 0, 2, "Avg Fitness", header_fmt);
    worksheet_write_string(worksheet, 0, 3, "Elapsed (s)", header_fmt);

    for (size_t i = 0; i < metrics.size(); ++i) {
        lxw_row_t row = (lxw_row_t)(i + 1);
        worksheet_write_number(worksheet, row, 0, (double)metrics[i].gen, NULL);
        worksheet_write_number(worksheet, row, 1, (double)metrics[i].best_fitness, NULL);
        worksheet_write_number(worksheet, row, 2, (double)metrics[i].avg_fitness, NULL);
        worksheet_write_number(worksheet, row, 3, (double)metrics[i].elapsed_s, NULL);
    }

    lxw_chart* chart = workbook_add_chart(workbook, LXW_CHART_LINE);
    std::string last_row_str = std::to_string(metrics.size() + 1);

    std::string cat_range = "=Convergence!$A$2:$A$" + last_row_str;
    std::string val_range_best = "=Convergence!$B$2:$B$" + last_row_str;
    std::string val_range_avg = "=Convergence!$C$2:$C$" + last_row_str;

    lxw_chart_series* series1 = chart_add_series(chart, cat_range.c_str(), val_range_best.c_str());
    chart_series_set_name(series1, "=Convergence!$B$1");

    lxw_chart_series* series2 = chart_add_series(chart, cat_range.c_str(), val_range_avg.c_str());
    chart_series_set_name(series2, "=Convergence!$C$1");

    chart_title_set_name(chart, "Training Fitness Convergence");
    chart_axis_set_name(chart->x_axis, "Generation");
    chart_axis_set_name(chart->y_axis, "Fitness Score");

    worksheet_insert_chart(worksheet, 1, 5, chart);

    workbook_close(workbook);
}

int main() {
    std::signal(SIGINT, SignalHandler);

    SimConfig config = LoadConfig("sim_config.txt");
    Vec2 spawn_pos;
    float spawn_heading = 0.0f;
    auto track = GenerateTrack(config.track_name, spawn_pos, spawn_heading);

    std::string export_folder = "Graphs/training_graphs/generation_to_fitness";
    g_export_xlsx_path = GraphExport::FormTrackXlsxPath(export_folder, config.track_name);
    std::cout << "[GraphExport] Initialized training workbook: " << g_export_xlsx_path << "\n";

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

    Candidate global_best = pop[0];
    float global_best_fitness = -1e9f;

    while (!g_stop_requested) {
        gen++;

        #pragma omp parallel for
        for (int i = 0; i < POP_SIZE; ++i) {
            pop[i].fitness = EvaluateRobot(pop[i].brain, track, spawn_pos, spawn_heading, config, gen);
        }

        std::sort(pop.begin(), pop.end(), [](const Candidate& a, const Candidate& b) {
            return a.fitness > b.fitness;
        });

        if (pop[0].fitness > global_best_fitness) {
            global_best_fitness = pop[0].fitness;
            global_best = pop[0];
            global_best.brain.Save("best_robot_model.txt");
        }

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
            log_file << gen << "," << global_best_fitness << "," << avg_fitness << "," << elapsed << "\n";
        }

        g_training_metrics.push_back({gen, global_best_fitness, avg_fitness, elapsed});

        if (gen % 25 == 0) {
            std::cout << "[Gen " << gen << " | " << elapsed << "s] All-Time Best: " 
                      << global_best_fitness << " | Gen Best: " << pop[0].fitness << "\n";
            WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
        }

        // Strict Elitism: Hall of Fame champion produces variants
        pop[0] = global_best;
        for (int i = 1; i < POP_SIZE; ++i) {
            std::mt19937 mutate_rng(gen * 100 + i);
            pop[i].brain = global_best.brain;
            pop[i].brain.Mutate(mutate_rng);
        }
    }

    std::cout << "\n[GraphExport] Finalizing Excel output on shutdown...\n";
    WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
    std::cout << "[GraphExport] Saved " << g_training_metrics.size() << " generations to " << g_export_xlsx_path << "\n";

    return 0;
}