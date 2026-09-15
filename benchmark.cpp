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
#include <fstream>
#include <iomanip>
#include <algorithm>
#include "xlsxwriter.h"

struct BenchmarkRow {
    double multiplier;
    int crashes;
    double crash_rate_pct;
    int finishes;
    double completion_rate_pct;
    double avg_completion_time_s;  // mean over finishers only
    bool has_finisher;
};

void ExportBenchmarkXlsx(const std::string& track_name, const std::vector<BenchmarkRow>& rows) {
    std::string folder = "Graphs/benchmark_graphs/noise_to_crash_rate";
    std::string filepath = GraphExport::FormTrackXlsxPath(folder, track_name);

    lxw_workbook* wb = workbook_new(filepath.c_str());
    if (!wb) return;
    lxw_worksheet* ws = workbook_add_worksheet(wb, "NoiseBenchmark");

    lxw_format* header_fmt = workbook_add_format(wb);
    format_set_bold(header_fmt);

    worksheet_write_string(ws, 0, 0, "Noise_Multiplier", header_fmt);
    worksheet_write_string(ws, 0, 1, "Crash_Rate_Pct", header_fmt);
    worksheet_write_string(ws, 0, 2, "Avg_Completion_Time_s", header_fmt);
    worksheet_write_string(ws, 0, 3, "Completion_Rate_Pct", header_fmt);

    for (size_t i = 0; i < rows.size(); ++i) {
        lxw_row_t r = (lxw_row_t)(i + 1);
        worksheet_write_number(ws, r, 0, rows[i].multiplier, NULL);
        worksheet_write_number(ws, r, 1, rows[i].crash_rate_pct, NULL);
        if (rows[i].has_finisher) {
            worksheet_write_number(ws, r, 2, rows[i].avg_completion_time_s, NULL);
        } else {
            worksheet_write_string(ws, r, 2, "N/A", NULL);
        }
        worksheet_write_number(ws, r, 3, rows[i].completion_rate_pct, NULL);
    }

    std::string num_rows_str = std::to_string(rows.size() + 1);

    lxw_chart* chart1 = workbook_add_chart(wb, LXW_CHART_LINE);
    std::string cat_range1 = "=NoiseBenchmark!$A$2:$A$" + num_rows_str;
    std::string val1_range = "=NoiseBenchmark!$B$2:$B$" + num_rows_str;
    lxw_chart_series* s1 = chart_add_series(chart1, cat_range1.c_str(), val1_range.c_str());
    chart_series_set_name(s1, "=NoiseBenchmark!$B$1");
    chart_title_set_name(chart1, "Sim-to-Real Crash Rate vs Noise Multiplier");
    chart_axis_set_name(chart1->x_axis, "Noise Multiplier (x)");
    chart_axis_set_name(chart1->y_axis, "Crash Rate (%)");
    worksheet_insert_chart(ws, 1, 4, chart1);

    lxw_chart* chart2 = workbook_add_chart(wb, LXW_CHART_LINE);
    std::string val2_range = "=NoiseBenchmark!$C$2:$C$" + num_rows_str;
    lxw_chart_series* s2 = chart_add_series(chart2, cat_range1.c_str(), val2_range.c_str());
    chart_series_set_name(s2, "=NoiseBenchmark!$C$1");
    chart_title_set_name(chart2, "Mean Completion Time (Finishers) vs Noise Multiplier");
    chart_axis_set_name(chart2->x_axis, "Noise Multiplier (x)");
    chart_axis_set_name(chart2->y_axis, "Completion Time (s)");
    worksheet_insert_chart(ws, 17, 4, chart2);

    workbook_close(wb);
    std::cout << "[GraphExport] Saved benchmark workbook: " << filepath << "\n";
}

int main() {
    SimConfig base_cfg = LoadConfig("sim_config.txt");
    Vec2 spawn_pos;
    float spawn_heading = 0.0f;
    FinishLine finish;
    auto base_track = GenerateTrack(base_cfg.track_name, spawn_pos, spawn_heading, &finish);
    const Wall* finish_seg = finish.has_finish ? &finish.segment : nullptr;

    NeuralBrain brain(base_cfg);
    if (!brain.Load("best_robot_model.txt")) {
        std::cerr << "Warning: Could not load best_robot_model.txt, evaluating default network.\n";
    }

    float multipliers[] = {0.0f, 0.5f, 1.0f, 2.0f};
    const int NUM_TRIALS = 50;
    const int MAX_STEPS = 800;

    std::cout << "=======================================================================\n";
    std::cout << " SIM-TO-REAL SENSITIVITY BENCHMARK (50 Trials per Tier)\n";
    std::cout << " Track: " << base_cfg.track_name << "\n";
    if (!finish.has_finish) {
        std::cout << " (track has no finish line: completion rate is 0% and time is N/A by definition)\n";
    }
    std::cout << "=======================================================================\n";
    std::cout << " Multiplier | Crashes | Crash Rate | Finished | Completion | Mean Time (Finishers)\n";
    std::cout << "-----------------------------------------------------------------------\n";

    std::ofstream csv("benchmark_results.csv");
    csv << "multiplier,crash_rate_pct,completion_rate_pct,avg_finish_time_s\n";

    std::vector<BenchmarkRow> benchmark_rows;

    for (float M : multipliers) {
        SimConfig cfg = base_cfg;
        cfg.tof_noise_std_m *= M;
        cfg.tof_noise_pct_of_range *= M;
        cfg.tof_dropout_rate *= M;
        cfg.wheel_slip_coefficient *= M;
        cfg.encoder_noise_base *= M;
        cfg.encoder_noise_speed_coeff *= M;
        cfg.wall_noise_std_m *= M;

        int crashes = 0;
        int finishes = 0;
        double total_finish_time = 0.0;

        for (int trial = 0; trial < NUM_TRIALS; ++trial) {
            std::mt19937 trial_rng(2000 + trial);
            auto active_track = PerturbTrack(base_track, cfg.wall_noise_std_m, trial_rng);

            Robot bot;
            bot.brain = brain;
            bot.Reset(spawn_pos, spawn_heading, cfg.tof_max_range_m);

            int steps_run = 0;
            for (int step = 0; step < MAX_STEPS; ++step) {
                bot.Step(active_track, cfg, trial_rng, finish_seg);
                steps_run++;
                if (!bot.alive || bot.finished) break;
            }

            // Three outcomes: crashed, finished, or ran out of steps (counted in neither).
            if (!bot.alive) {
                crashes++;
            } else if (bot.finished) {
                finishes++;
                total_finish_time += (steps_run * SIMULATION_DT);
            }
        }

        float crash_rate = (float)crashes / NUM_TRIALS * 100.0f;
        float completion_rate = (float)finishes / NUM_TRIALS * 100.0f;
        BenchmarkRow row;
        row.multiplier = (double)M;
        row.crashes = crashes;
        row.crash_rate_pct = (double)crash_rate;
        row.finishes = finishes;
        row.completion_rate_pct = (double)completion_rate;

        std::cout << "  " << std::setw(8) << std::fixed << std::setprecision(1) << M << "x | "
                  << std::setw(7) << crashes << " | "
                  << std::setw(9) << std::setprecision(1) << crash_rate << "% | "
                  << std::setw(8) << finishes << " | "
                  << std::setw(9) << std::setprecision(1) << completion_rate << "% | ";
        if (finishes > 0) {
            double avg_time = total_finish_time / finishes;
            row.avg_completion_time_s = avg_time;
            row.has_finisher = true;
            std::cout << std::setw(10) << std::setprecision(2) << avg_time << " s\n";
            csv << M << "," << crash_rate << "," << completion_rate << "," << avg_time << "\n";
        } else {
            row.avg_completion_time_s = 0.0;
            row.has_finisher = false;
            std::cout << std::setw(10) << "N/A (no finishers)\n";
            csv << M << "," << crash_rate << "," << completion_rate << ",N/A\n";
        }

        benchmark_rows.push_back(row);
    }
    std::cout << "=======================================================================\n";
    std::cout << "Benchmark results exported to benchmark_results.csv\n";

    ExportBenchmarkXlsx(base_cfg.track_name, benchmark_rows);

    return 0;
}