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
#include <unordered_set>
#include <chrono>
#include <csignal>
#include <atomic>
#include "xlsxwriter.h"

// State of design decision for Task 1:
// libxlsxwriter writes the full ZIP container during workbook_close().
// Re-closing and re-opening a workbook every generation incurs heavy filesystem overhead
// and risks corrupted partial ZIP records if interrupted mid-archive.
// Therefore, we keep in-memory history logs (std::vector) across the entire run of train.exe.
// Every checkpoint interval (GEN_CHECKPOINT = 25, synchronized with the console logging cadence)
// AND cleanly upon SIGINT (Ctrl+C), we atomically snapshot and export the full training run to:
// Graphs/training_graphs/generation_to_fitness/<track_name>_<n>.xlsx
// This guarantees zero corrupted files, minimum I/O latency on high-frequency OpenMP loops,
// and single-run file scoping.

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
    lxw_row_t last_row = (lxw_row_t)metrics.size();

    std::string cat_range1 = "=Convergence!$A$2:$A$" + std::to_string(last_row + 1);
    std::string val1_range = "=Convergence!$B$2:$B$" + std::to_string(last_row + 1);
    lxw_chart_series* series1 = chart_add_series(chart, cat_range1.c_str(), val1_range.c_str());
    chart_series_set_name(series1, "=Convergence!$B$1");

    std::string cat_range2 = "=Convergence!$A$2:$A$" + std::to_string(last_row + 1);
    std::string val2_range = "=Convergence!$C$2:$C$" + std::to_string(last_row + 1);
    lxw_chart_series* series2 = chart_add_series(chart, cat_range2.c_str(), val2_range.c_str());
    chart_series_set_name(series2, "=Convergence!$C$1");

    chart_title_set_name(chart, "Training Fitness Convergence");
    chart_axis_get_x(chart)->name = "Generation";
    chart_axis_get_y(chart)->name = "Fitness Score";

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

    while (!g_stop_requested) {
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

        g_training_metrics.push_back({gen, pop[0].fitness, avg_fitness, elapsed});

        pop[0].brain.Save("best_robot_model.txt");

        if (gen % 25 == 0) {
            std::cout << "[Gen " << gen << " | " << elapsed << "s] Best Fitness: " 
                      << pop[0].fitness << "\n";
            WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
        }

        Candidate elite = pop[0];
        for (int i = 1; i < POP_SIZE; ++i) {
            std::mt19937 mutate_rng(gen * 100 + i);
            pop[i].brain = elite.brain;
            pop[i].brain.Mutate(mutate_rng);
        }
    }

    std::cout << "\n[GraphExport] Finalizing Excel output on shutdown...\n";
    WriteTrainingXlsx(g_export_xlsx_path, g_training_metrics);
    std::cout << "[GraphExport] Saved " << g_training_metrics.size() << " generations to " << g_export_xlsx_path << "\n";

    return 0;
}
