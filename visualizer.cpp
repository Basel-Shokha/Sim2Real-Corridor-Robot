#include "raylib.h"
#include "Types.hpp"
#include "Raycast.hpp"
#include "Brain.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "SimConfig.hpp"
#include "GraphExportHelper.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <deque>
#include "xlsxwriter.h"

struct TelemetryRecord {
    float time;
    float v_l;
    float eff_v_l;
    float v_r;
    float eff_v_r;
    float dists[3];
    float raw_center_dist;
};

void ExportRunMotorVelocity(const std::string& track_name, const std::vector<TelemetryRecord>& records) {
    if (records.empty()) return;

    std::string folder = "Graphs/visual_graphs/time_to_motor_velocity";
    std::string filepath = GraphExport::FormTrackXlsxPath(folder, track_name);

    lxw_workbook* wb = workbook_new(filepath.c_str());
    if (!wb) return;
    lxw_worksheet* ws = workbook_add_worksheet(wb, "MotorVelocity");

    lxw_format* header_fmt = workbook_add_format(wb);
    format_set_bold(header_fmt);

    worksheet_write_string(ws, 0, 0, "Time", header_fmt);
    worksheet_write_string(ws, 0, 1, "v_l_cmd", header_fmt);
    worksheet_write_string(ws, 0, 2, "v_l_eff", header_fmt);
    worksheet_write_string(ws, 0, 3, "v_r_cmd", header_fmt);
    worksheet_write_string(ws, 0, 4, "v_r_eff", header_fmt);

    for (size_t i = 0; i < records.size(); ++i) {
        lxw_row_t row = (lxw_row_t)(i + 1);
        worksheet_write_number(ws, row, 0, (double)records[i].time, NULL);
        worksheet_write_number(ws, row, 1, (double)records[i].v_l, NULL);
        worksheet_write_number(ws, row, 2, (double)records[i].eff_v_l, NULL);
        worksheet_write_number(ws, row, 3, (double)records[i].v_r, NULL);
        worksheet_write_number(ws, row, 4, (double)records[i].eff_v_r, NULL);
    }

    lxw_chart* chart = workbook_add_chart(wb, LXW_CHART_LINE);
    std::string num_rows_str = std::to_string(records.size() + 1);

    std::string cat_range_s1 = "=MotorVelocity!$A$2:$A$" + num_rows_str;
    std::string val_range_s1 = "=MotorVelocity!$B$2:$B$" + num_rows_str;
    lxw_chart_series* s1 = chart_add_series(chart, cat_range_s1.c_str(), val_range_s1.c_str());
    chart_series_set_name(s1, "=MotorVelocity!$B$1");

    std::string cat_range_s2 = "=MotorVelocity!$A$2:$A$" + num_rows_str;
    std::string val_range_s2 = "=MotorVelocity!$C$2:$C$" + num_rows_str;
    lxw_chart_series* s2 = chart_add_series(chart, cat_range_s2.c_str(), val_range_s2.c_str());
    chart_series_set_name(s2, "=MotorVelocity!$C$1");

    std::string cat_range_s3 = "=MotorVelocity!$A$2:$A$" + num_rows_str;
    std::string val_range_s3 = "=MotorVelocity!$D$2:$D$" + num_rows_str;
    lxw_chart_series* s3 = chart_add_series(chart, cat_range_s3.c_str(), val_range_s3.c_str());
    chart_series_set_name(s3, "=MotorVelocity!$D$1");

    std::string cat_range_s4 = "=MotorVelocity!$A$2:$A$" + num_rows_str;
    std::string val_range_s4 = "=MotorVelocity!$E$2:$E$" + num_rows_str;
    lxw_chart_series* s4 = chart_add_series(chart, cat_range_s4.c_str(), val_range_s4.c_str());
    chart_series_set_name(s4, "=MotorVelocity!$E$1");

    chart_title_set_name(chart, "Commanded vs Effective Wheel Velocity");
    chart_axis_get_x(chart)->name = "Time (s)";
    chart_axis_get_y(chart)->name = "Velocity (m/s)";

    worksheet_insert_chart(ws, 1, 6, chart);
    workbook_close(wb);
    std::cout << "[GraphExport] Saved motor velocity telemetry: " << filepath << "\n";
}

void ExportRunSensorReadings(const std::string& track_name, const std::vector<TelemetryRecord>& records) {
    if (records.empty()) return;

    std::string folder = "Graphs/visual_graphs/time_to_sensor_readings";
    std::string filepath = GraphExport::FormTrackXlsxPath(folder, track_name);

    lxw_workbook* wb = workbook_new(filepath.c_str());
    if (!wb) return;
    lxw_worksheet* ws = workbook_add_worksheet(wb, "SensorReadings");

    lxw_format* header_fmt = workbook_add_format(wb);
    format_set_bold(header_fmt);

    worksheet_write_string(ws, 0, 0, "Time", header_fmt);
    worksheet_write_string(ws, 0, 1, "Left", header_fmt);
    worksheet_write_string(ws, 0, 2, "Right", header_fmt);
    worksheet_write_string(ws, 0, 3, "Center_Filtered", header_fmt);
    worksheet_write_string(ws, 0, 4, "Center_Raw", header_fmt);

    for (size_t i = 0; i < records.size(); ++i) {
        lxw_row_t row = (lxw_row_t)(i + 1);
        worksheet_write_number(ws, row, 0, (double)records[i].time, NULL);
        worksheet_write_number(ws, row, 1, (double)records[i].dists[0], NULL);
        worksheet_write_number(ws, row, 2, (double)records[i].dists[2], NULL);
        worksheet_write_number(ws, row, 3, (double)records[i].dists[1], NULL);
        worksheet_write_number(ws, row, 4, (double)records[i].raw_center_dist, NULL);
    }

    lxw_chart* chart = workbook_add_chart(wb, LXW_CHART_LINE);
    std::string num_rows_str = std::to_string(records.size() + 1);

    std::string cat_range_sr1 = "=SensorReadings!$A$2:$A$" + num_rows_str;
    std::string val_range_sr1 = "=SensorReadings!$B$2:$B$" + num_rows_str;
    lxw_chart_series* s1 = chart_add_series(chart, cat_range_sr1.c_str(), val_range_sr1.c_str());
    chart_series_set_name(s1, "=SensorReadings!$B$1");

    std::string cat_range_sr2 = "=SensorReadings!$A$2:$A$" + num_rows_str;
    std::string val_range_sr2 = "=SensorReadings!$C$2:$C$" + num_rows_str;
    lxw_chart_series* s2 = chart_add_series(chart, cat_range_sr2.c_str(), val_range_sr2.c_str());
    chart_series_set_name(s2, "=SensorReadings!$C$1");

    std::string cat_range_sr3 = "=SensorReadings!$A$2:$A$" + num_rows_str;
    std::string val_range_sr3 = "=SensorReadings!$D$2:$D$" + num_rows_str;
    lxw_chart_series* s3 = chart_add_series(chart, cat_range_sr3.c_str(), val_range_sr3.c_str());
    chart_series_set_name(s3, "=SensorReadings!$D$1");

    std::string cat_range_sr4 = "=SensorReadings!$A$2:$A$" + num_rows_str;
    std::string val_range_sr4 = "=SensorReadings!$E$2:$E$" + num_rows_str;
    lxw_chart_series* s4 = chart_add_series(chart, cat_range_sr4.c_str(), val_range_sr4.c_str());
    chart_series_set_name(s4, "=SensorReadings!$E$1");

    chart_title_set_name(chart, "ToF Sensor Readings and Glitch Filtering");
    chart_axis_get_x(chart)->name = "Time (s)";
    chart_axis_get_y(chart)->name = "Distance (m)";

    worksheet_insert_chart(ws, 1, 6, chart);
    workbook_close(wb);
    std::cout << "[GraphExport] Saved sensor telemetry: " << filepath << "\n";
}

int main() {
    SimConfig config = LoadConfig("sim_config.txt");
    const int screenWidth = 1100;
    const int screenHeight = 850;
    
    InitWindow(screenWidth, screenHeight, "Autonomous 3-ToF Robot - Live Simulation Dashboard");
    SetTargetFPS(60);

    Vec2 spawn_pos;
    float spawn_heading = 0.0f;
    auto track = GenerateTrack(config.track_name, spawn_pos, spawn_heading);

    const float render_scale = 90.0f;
    Camera2D camera = {0};
    camera.offset = {screenWidth / 2.0f, screenHeight / 2.0f};
    camera.target = {spawn_pos.x * render_scale, spawn_pos.y * render_scale};
    camera.zoom = 1.1f;
    camera.rotation = 0.0f;

    Robot bot;
    bot.Reset(spawn_pos, spawn_heading, config.tof_max_range_m);

    if (bot.brain.Load("best_robot_model.txt")) {
        std::cout << "Loaded checkpoint model from best_robot_model.txt\n";
    } else {
        std::cout << "No trained model found. Running default network.\n";
    }

    std::mt19937 rng(1234);

    bool paused = false;
    bool step_once = false;
    float sim_speed = 1.0f;
    std::vector<Vec2> trail;
    float time_accum = 0.0f;
    
    std::deque<TelemetryRecord> telemetry_history;
    std::vector<TelemetryRecord> full_run_records;
    
    float elapsed_time = 0.0f;
    const float tiers[] = {10.0f, 25.0f, 60.0f, 90.0f, 120.0f};
    int current_window_tier = 0;

    auto HandleRunEndAndReset = [&](bool was_collision) {
        if (!full_run_records.empty()) {
            std::cout << (was_collision ? "[Reset] Collision triggered run termination.\n" 
                                        : "[Reset] User initiated manual run termination.\n");
            ExportRunMotorVelocity(config.track_name, full_run_records);
            ExportRunSensorReadings(config.track_name, full_run_records);
        }
        bot.Reset(spawn_pos, spawn_heading, config.tof_max_range_m);
        trail.clear();
        elapsed_time = 0.0f;
        current_window_tier = 0;
        telemetry_history.clear();
        full_run_records.clear();
        time_accum = 0.0f;
    };

    while (!WindowShouldClose()) {
        if (IsKeyDown(KEY_RIGHT_BRACKET)) {
            bot.brain.hw.side_angle_deg = std::min(90.0f, bot.brain.hw.side_angle_deg + 0.5f);
        }
        if (IsKeyDown(KEY_LEFT_BRACKET)) {
            bot.brain.hw.side_angle_deg = std::max(25.0f, bot.brain.hw.side_angle_deg - 0.5f);
        }
        if (IsKeyDown(KEY_EQUAL)) {
            bot.brain.hw.track_width = std::min(0.160f, bot.brain.hw.track_width + 0.0005f);
        }
        if (IsKeyDown(KEY_MINUS)) {
            bot.brain.hw.track_width = std::max(0.090f, bot.brain.hw.track_width - 0.0005f);
        }
        if (IsKeyPressed(KEY_SPACE)) {
            paused = !paused;
        }
        if (paused && IsKeyPressed(KEY_PERIOD)) {
            step_once = true;
        }
        if (IsKeyPressed(KEY_ONE)) { sim_speed = 0.25f; }
        if (IsKeyPressed(KEY_TWO)) { sim_speed = 1.0f; }
        if (IsKeyPressed(KEY_THREE)) { sim_speed = 3.0f; }

        if (IsKeyPressed(KEY_R)) {
            HandleRunEndAndReset(false);
        }

        if (!paused || step_once) {
            if (step_once) {
                time_accum = SIMULATION_DT;
                step_once = false;
            } else {
                time_accum += GetFrameTime() * sim_speed;
            }
            
            while (time_accum >= SIMULATION_DT) {
                bot.Step(track, config, rng);
                elapsed_time += SIMULATION_DT;
                time_accum -= SIMULATION_DT;

                if (current_window_tier < 4 && elapsed_time > tiers[current_window_tier]) {
                    current_window_tier++;
                }

                float window_size = tiers[current_window_tier];
                while (!telemetry_history.empty() && telemetry_history.front().time < elapsed_time - window_size) {
                    telemetry_history.pop_front();
                }

                TelemetryRecord pt;
                pt.time = elapsed_time;
                pt.v_l = bot.v_l;
                pt.eff_v_l = bot.last_eff_v_l;
                pt.v_r = bot.v_r;
                pt.eff_v_r = bot.last_eff_v_r;
                pt.dists[0] = bot.dists[0];
                pt.dists[1] = bot.dists[1];
                pt.dists[2] = bot.dists[2];
                pt.raw_center_dist = bot.last_raw_center_dist;

                telemetry_history.push_back(pt);
                full_run_records.push_back(pt);
                trail.push_back(bot.pos);

                if (!bot.alive) {
                    HandleRunEndAndReset(true);
                    break;
                }
            }
        }

        Vector2 botScreenPos = {bot.pos.x * render_scale, bot.pos.y * render_scale};
        camera.target.x += (botScreenPos.x - camera.target.x) * 0.1f;
        camera.target.y += (botScreenPos.y - camera.target.y) * 0.1f;

        BeginDrawing();
        ClearBackground(GetColor(0x181a20ff));

        BeginMode2D(camera);

        for (size_t i = 1; i < trail.size(); ++i) {
            DrawLineEx(
                {trail[i-1].x * render_scale, trail[i-1].y * render_scale},
                {trail[i].x * render_scale, trail[i].y * render_scale},
                1.5f,
                Fade(GREEN, 0.4f)
            );
        }

        for (const auto& w : track) {
            DrawLineEx(
                {w.p1.x * render_scale, w.p1.y * render_scale},
                {w.p2.x * render_scale, w.p2.y * render_scale},
                3.5f,
                GetColor(0xdce0e8ff)
            );
        }

        for (int i = 0; i < 3; ++i) {
            float mount_angle_rad = config.sensors[i].angle_deg * (PI_F / 180.0f);
            float a = bot.theta + mount_angle_rad;
            
            float world_x = bot.pos.x + std::cos(bot.theta)*config.sensors[i].x_m - std::sin(bot.theta)*config.sensors[i].y_m;
            float world_y = bot.pos.y + std::sin(bot.theta)*config.sensors[i].x_m + std::cos(bot.theta)*config.sensors[i].y_m;

            Vector2 sensorPos = { world_x * render_scale, world_y * render_scale };
            Vector2 hitPoint = {
                (world_x + std::cos(a) * bot.dists[i]) * render_scale,
                (world_y + std::sin(a) * bot.dists[i]) * render_scale
            };
            DrawLineV(sensorPos, hitPoint, RED);
            DrawCircleV(hitPoint, 4.0f, MAROON);
        }

        float chassis_width = config.chassis_width_m * render_scale;
        float chassis_length = config.chassis_length_m * render_scale;
        Rectangle chassis = {
            botScreenPos.x, botScreenPos.y,
            chassis_length, chassis_width
        };
        Vector2 origin = {chassis_length * 0.4f, chassis_width * 0.5f};
        DrawRectanglePro(chassis, origin, bot.theta * 180.0f / PI_F, GetColor(0x32a852ff));

        float wheel_len = config.wheel_length_m * render_scale;
        float wheel_w = config.wheel_width_m * render_scale;
        float wheel_offset = config.wheel_offset_from_center_m * render_scale;
        
        Vector2 wheelPos1 = {
            botScreenPos.x - std::cos(bot.theta) * 0.02f * render_scale - std::sin(bot.theta) * wheel_offset,
            botScreenPos.y - std::sin(bot.theta) * 0.02f * render_scale + std::cos(bot.theta) * wheel_offset
        };
        Vector2 wheelPos2 = {
            botScreenPos.x - std::cos(bot.theta) * 0.02f * render_scale + std::sin(bot.theta) * wheel_offset,
            botScreenPos.y - std::sin(bot.theta) * 0.02f * render_scale - std::cos(bot.theta) * wheel_offset
        };
        
        DrawRectanglePro({wheelPos1.x, wheelPos1.y, wheel_len, wheel_w}, {wheel_len / 2.0f, wheel_w / 2.0f}, bot.theta * 180.0f / PI_F, DARKGRAY);
        DrawRectanglePro({wheelPos2.x, wheelPos2.y, wheel_len, wheel_w}, {wheel_len / 2.0f, wheel_w / 2.0f}, bot.theta * 180.0f / PI_F, DARKGRAY);

        DrawLine(
            botScreenPos.x, botScreenPos.y,
            botScreenPos.x + std::cos(bot.theta) * 20.0f,
            botScreenPos.y + std::sin(bot.theta) * 20.0f,
            WHITE
        );

        EndMode2D();

        DrawRectangle(20, 20, 340, 235, Fade(BLACK, 0.82f));
        DrawRectangleLines(20, 20, 340, 235, DARKGRAY);

        DrawText("HARDWARE & SENSOR TELEMETRY", 35, 30, 14, YELLOW);
        DrawText(TextFormat("Side ToF Angle : %.1f deg ([ / ])", bot.brain.hw.side_angle_deg), 35, 50, 14, RAYWHITE);
        DrawText(TextFormat("Axle Width     : %.1f mm (- / =)", bot.brain.hw.track_width * 1000.0f), 35, 70, 14, RAYWHITE);
        DrawText(TextFormat("Left ToF (m)   : %.2f", bot.dists[0]), 35, 95, 14, RED);
        DrawText(TextFormat("Center ToF (m) : %.2f (Raw: %.2f)", bot.dists[1], bot.last_raw_center_dist), 35, 115, 14, ORANGE);
        DrawText(TextFormat("Right ToF (m)  : %.2f", bot.dists[2]), 35, 135, 14, PINK);
        DrawText(TextFormat("Motors (m/s)   : L:%.2f  R:%.2f", bot.v_l, bot.v_r), 35, 160, 14, SKYBLUE);
        DrawText(TextFormat("Sim Speed      : %.2f x (1:0.25, 2:1.0, 3:3.0)", sim_speed), 35, 185, 12, GREEN);
        DrawText("[SPACE] Pause   [.] Step   [R] Reset", 35, 208, 12, GRAY);

        DrawRectangle(730, 530, 340, 290, Fade(BLACK, 0.82f));
        DrawRectangleLines(730, 530, 340, 290, DARKGRAY);
        DrawText("GRAPHICAL TELEMETRY HISTORY", 745, 540, 14, YELLOW);

        DrawRectangle(740, 560, 320, 100, GetColor(0x0e1012ff));
        DrawRectangleLines(740, 560, 320, 100, DARKGRAY);
        DrawText("Velocity (Solid: Command, Dim: Effective)", 745, 665, 11, GRAY);

        DrawRectangle(740, 700, 320, 100, GetColor(0x0e1012ff));
        DrawRectangleLines(740, 700, 320, 100, DARKGRAY);
        DrawText("ToF: L(Red) R(Pink) C-Filt(Orange) C-Raw(White)", 745, 805, 11, GRAY);

        float window_size = tiers[current_window_tier];
        float min_t = (elapsed_time < window_size) ? 0.0f : (elapsed_time - window_size);

        if (telemetry_history.size() > 1) {
            for (size_t i = 1; i < telemetry_history.size(); ++i) {
                const auto& p1 = telemetry_history[i - 1];
                const auto& p2 = telemetry_history[i];
                
                float x1 = 740 + ((p1.time - min_t) / window_size) * 320.0f;
                float x2 = 740 + ((p2.time - min_t) / window_size) * 320.0f;
                
                auto vel_y = [](float v) -> float {
                    float norm = (v + 0.5f) / 1.0f;
                    return 660.0f - norm * 100.0f;
                };
                DrawLineV({x1, vel_y(p1.v_l)}, {x2, vel_y(p2.v_l)}, GetColor(0x32a852ff));
                DrawLineV({x1, vel_y(p1.eff_v_l)}, {x2, vel_y(p2.eff_v_l)}, GetColor(0x8ae6a0ff));
                
                DrawLineV({x1, vel_y(p1.v_r)}, {x2, vel_y(p2.v_r)}, GetColor(0x3280a8ff));
                DrawLineV({x1, vel_y(p1.eff_v_r)}, {x2, vel_y(p2.eff_v_r)}, GetColor(0x8ac7e6ff));
                
                auto dist_y = [&](float d) -> float {
                    float norm = d / config.tof_max_range_m;
                    return 800.0f - norm * 100.0f;
                };
                DrawLineV({x1, dist_y(p1.dists[0])}, {x2, dist_y(p2.dists[0])}, RED);
                DrawLineV({x1, dist_y(p1.dists[2])}, {x2, dist_y(p2.dists[2])}, PINK);
                DrawLineV({x1, dist_y(p1.dists[1])}, {x2, dist_y(p2.dists[1])}, ORANGE);
                DrawLineV({x1, dist_y(p1.raw_center_dist)}, {x2, dist_y(p2.raw_center_dist)}, Fade(WHITE, 0.6f));
            }
        }

        if (paused) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.5f));
            DrawText("PAUSED", screenWidth / 2 - 80, screenHeight / 2 - 20, 40, RED);
            DrawText("Press SPACE to Resume or '.' to Step", screenWidth / 2 - 160, screenHeight / 2 + 30, 20, RAYWHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
