#include "raylib.h"
#include "Types.hpp"
#include "Raycast.hpp"
#include "Brain.hpp"
#include "Track.hpp"
#include "Robot.hpp"
#include "SimConfig.hpp"
#include <iostream>
#include <string>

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
    bot.Reset(spawn_pos, spawn_heading);

    if (bot.brain.Load("best_robot_model.txt")) {
        std::cout << "Loaded checkpoint model from best_robot_model.txt\n";
    } else {
        std::cout << "No trained model found. Running default network.\n";
    }

    std::mt19937 rng(1234);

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
        if (IsKeyPressed(KEY_R)) {
            bot.Reset(spawn_pos, spawn_heading);
        }

        bot.Step(track, rng);

        // Only reset if the robot physically hits a wall
        if (!bot.alive) {
            bot.Reset(spawn_pos, spawn_heading);
        }

        Vector2 botScreenPos = {bot.pos.x * render_scale, bot.pos.y * render_scale};
        camera.target.x += (botScreenPos.x - camera.target.x) * 0.1f;
        camera.target.y += (botScreenPos.y - camera.target.y) * 0.1f;

        BeginDrawing();
        ClearBackground(GetColor(0x181a20ff));

        BeginMode2D(camera);

        // Draw Walls
        for (const auto& w : track) {
            DrawLineEx(
                {w.p1.x * render_scale, w.p1.y * render_scale},
                {w.p2.x * render_scale, w.p2.y * render_scale},
                3.5f,
                GetColor(0xdce0e8ff)
            );
        }

        // Draw 3 ToF Beams
        float phi = bot.brain.hw.side_angle_deg * (PI_F / 180.0f);
        float angles[3] = {-phi, 0.0f, phi};

        for (int i = 0; i < 3; ++i) {
            float a = bot.theta + angles[i];
            Vector2 hitPoint = {
                (bot.pos.x + std::cos(a) * bot.dists[i]) * render_scale,
                (bot.pos.y + std::sin(a) * bot.dists[i]) * render_scale
            };
            DrawLineV(botScreenPos, hitPoint, RED);
            DrawCircleV(hitPoint, 4.0f, MAROON);
        }

        // Draw Chassis
        float chassis_width = 0.08f * render_scale;
        float chassis_length = 0.10f * render_scale;
        Rectangle chassis = {
            botScreenPos.x, botScreenPos.y,
            chassis_length, chassis_width
        };
        Vector2 origin = {chassis_length * 0.4f, chassis_width * 0.5f};
        DrawRectanglePro(chassis, origin, bot.theta * 180.0f / PI_F, GetColor(0x32a852ff));

        // Draw Wheels
        float wheel_len = 0.04f * render_scale;
        float wheel_w = 0.015f * render_scale;
        float wheel_offset = 0.03f * render_scale;
        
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

        // Heading Vector
        DrawLine(
            botScreenPos.x, botScreenPos.y,
            botScreenPos.x + std::cos(bot.theta) * 20.0f,
            botScreenPos.y + std::sin(bot.theta) * 20.0f,
            WHITE
        );

        EndMode2D();

        // Telemetry Dashboard
        DrawRectangle(20, 20, 340, 220, Fade(BLACK, 0.82f));
        DrawRectangleLines(20, 20, 340, 220, DARKGRAY);

        DrawText("HARDWARE & SENSOR TELEMETRY", 35, 30, 14, YELLOW);
        DrawText(TextFormat("Side ToF Angle : %.1f deg ([ / ])", bot.brain.hw.side_angle_deg), 35, 55, 14, RAYWHITE);
        DrawText(TextFormat("Axle Width     : %.1f mm (- / =)", bot.brain.hw.track_width * 1000.0f), 35, 75, 14, RAYWHITE);
        DrawText(TextFormat("Left ToF (m)   : %.2f", bot.dists[0]), 35, 105, 14, RED);
        DrawText(TextFormat("Center ToF (m) : %.2f", bot.dists[1]), 35, 125, 14, RED);
        DrawText(TextFormat("Right ToF (m)  : %.2f", bot.dists[2]), 35, 145, 14, RED);
        DrawText(TextFormat("Motors (m/s)   : L:%.2f  R:%.2f", bot.v_l, bot.v_r), 35, 175, 14, SKYBLUE);
        DrawText("[R] Reset Position", 35, 205, 12, GRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}