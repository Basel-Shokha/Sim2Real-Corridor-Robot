#include "Brain.hpp"
#include "SimConfig.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>

int main(int argc, char* argv[]) {
    std::string model_path = "best_robot_model.txt";
    std::string header_path = "weights.h";
    if (argc > 1) model_path = argv[1];
    if (argc > 2) header_path = argv[2];

    SimConfig cfg = LoadConfig("sim_config.txt");

    NeuralBrain brain;
    if (!brain.Load(model_path)) {
        std::cerr << "Warning: Unable to load " << model_path << ", generating with random weights.\n";
    }

    std::ofstream h(header_path);
    if (!h.is_open()) return 1;

    h << "/**\n"
      << " * AUTONOMOUS 3-TOF ROBOT FIRMWARE WEIGHTS & HARDWARE CONTROL (C99)\n"
      << " * Zero Dynamic Memory Allocation (Flash/ROM Static Storage)\n"
      << " */\n\n"
      << "#ifndef ROBOT_WEIGHTS_H\n"
      << "#define ROBOT_WEIGHTS_H\n\n"
      << "#include <math.h>\n"
      << "#include <stdbool.h>\n\n"
      << "#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n"
      << "#define NN_NUM_INPUTS   5\n"
      << "#define NN_NUM_HIDDEN   8\n"
      << "#define NN_NUM_OUTPUTS  2\n\n"
      << "/* Physical Robot Hardware Parameters */\n"
      << "#define ROBOT_TRACK_WIDTH_M           " << std::fixed << std::setprecision(4) << cfg.track_width_m << "f\n"
      << "#define ROBOT_WHEEL_RADIUS_M          " << std::fixed << std::setprecision(4) << cfg.wheel_radius_m << "f\n"
      << "#define ROBOT_MAX_LINEAR_SPEED_MPS    " << std::fixed << std::setprecision(3) << cfg.max_linear_speed_mps << "f\n"
      << "#define HARDWARE_SAFETY_CUTOFF_M      " << std::fixed << std::setprecision(4) << cfg.chassis_collision_radius_m << "f\n\n"
      << "/* Exact Physical Sensor Mount Geometry */\n"
      << "#define SENSOR_0_OFFSET_X_M           " << std::fixed << std::setprecision(4) << cfg.sensors[0].x_m << "f\n"
      << "#define SENSOR_0_OFFSET_Y_M           " << std::fixed << std::setprecision(4) << cfg.sensors[0].y_m << "f\n"
      << "#define SENSOR_0_MOUNT_ANGLE_DEG      " << std::fixed << std::setprecision(2) << cfg.sensors[0].angle_deg << "f\n\n"
      << "#define SENSOR_1_OFFSET_X_M           " << std::fixed << std::setprecision(4) << cfg.sensors[1].x_m << "f\n"
      << "#define SENSOR_1_OFFSET_Y_M           " << std::fixed << std::setprecision(4) << cfg.sensors[1].y_m << "f\n"
      << "#define SENSOR_1_MOUNT_ANGLE_DEG      " << std::fixed << std::setprecision(2) << cfg.sensors[1].angle_deg << "f\n\n"
      << "#define SENSOR_2_OFFSET_X_M           " << std::fixed << std::setprecision(4) << cfg.sensors[2].x_m << "f\n"
      << "#define SENSOR_2_OFFSET_Y_M           " << std::fixed << std::setprecision(4) << cfg.sensors[2].y_m << "f\n"
      << "#define SENSOR_2_MOUNT_ANGLE_DEG      " << std::fixed << std::setprecision(2) << cfg.sensors[2].angle_deg << "f\n\n";

    h << "static const float W1[5][8] = {\n" << std::fixed << std::setprecision(7);
    for (int i = 0; i < 5; ++i) {
        h << "    { ";
        for (int j = 0; j < 8; ++j) {
            h << brain.w1[i][j] << "f" << (j + 1 < 8 ? ", " : "");
        }
        h << " }" << (i + 1 < 5 ? ",\n" : "\n");
    }
    h << "};\n\nstatic const float B1[8] = {\n    ";
    for (int j = 0; j < 8; ++j) {
        h << brain.b1[j] << "f" << (j + 1 < 8 ? ", " : "");
    }
    h << "\n};\n\nstatic const float W2[8][2] = {\n";
    for (int i = 0; i < 8; ++i) {
        h << "    { ";
        for (int j = 0; j < 2; ++j) {
            h << brain.w2[i][j] << "f" << (j + 1 < 2 ? ", " : "");
        }
        h << " }" << (i + 1 < 8 ? ",\n" : "\n");
    }
    h << "};\n\nstatic const float B2[2] = {\n    ";
    for (int j = 0; j < 2; ++j) {
        h << brain.b2[j] << "f" << (j + 1 < 2 ? ", " : "");
    }
    h << "\n};\n\n";

    h << R"(static inline float nn_tanh_approx(float x) {
    if (x < -3.0f) return -1.0f;
    if (x > 3.0f) return 1.0f;
    return tanhf(x);
}

static inline void NN_Forward(const float in[5], float out[2]) {
    float h[8];
    for (int j = 0; j < 8; ++j) {
        float sum = B1[j];
        for (int i = 0; i < 5; ++i) sum += in[i] * W1[i][j];
        h[j] = nn_tanh_approx(sum);
    }
    for (int k = 0; k < 2; ++k) {
        float sum = B2[k];
        for (int j = 0; j < 8; ++j) sum += h[j] * W2[j][k];
        out[k] = nn_tanh_approx(sum);
    }
}

static inline bool Hardware_Safety_Check(const float dists_m[3]) {
    return (dists_m[0] > HARDWARE_SAFETY_CUTOFF_M &&
            dists_m[1] > HARDWARE_SAFETY_CUTOFF_M &&
            dists_m[2] > HARDWARE_SAFETY_CUTOFF_M);
}

typedef enum {
    FW_STATE_NAVIGATING,
    FW_STATE_SCAN_LEFT,
    FW_STATE_SCAN_RIGHT,
    FW_STATE_SCAN_ALIGN
} FirmwareRobotState;

typedef struct {
    FirmwareRobotState state;
    float target_angle;
    float start_heading;
    float left_dist;
    float right_dist;
} ScanStateMachine;

static inline void Step_Recovery_StateMachine(ScanStateMachine* sm, float current_heading, const float dists[3], float* out_vl, float* out_vr) {
    const float SCAN_ROTATION_SPEED = 0.20f;
    switch(sm->state) {
        case FW_STATE_NAVIGATING:
            if (dists[1] < 0.12f) {
                sm->state = FW_STATE_SCAN_LEFT;
                sm->start_heading = current_heading;
                sm->target_angle = sm->start_heading + 1.5707963f;
                *out_vl = -SCAN_ROTATION_SPEED;
                *out_vr = SCAN_ROTATION_SPEED;
            }
            break;
        case FW_STATE_SCAN_LEFT:
            *out_vl = -SCAN_ROTATION_SPEED;
            *out_vr = SCAN_ROTATION_SPEED;
            if (current_heading >= sm->target_angle) {
                sm->left_dist = dists[1];
                sm->state = FW_STATE_SCAN_RIGHT;
                sm->target_angle = sm->start_heading - 1.5707963f;
            }
            break;
        case FW_STATE_SCAN_RIGHT:
            *out_vl = SCAN_ROTATION_SPEED;
            *out_vr = -SCAN_ROTATION_SPEED;
            if (current_heading <= sm->target_angle) {
                sm->right_dist = dists[1];
                sm->state = FW_STATE_SCAN_ALIGN;
                sm->target_angle = (sm->left_dist > sm->right_dist)
                                   ? (sm->start_heading + 1.5707963f)
                                   : (sm->start_heading - 1.5707963f);
            }
            break;
        case FW_STATE_SCAN_ALIGN: {
            float diff = sm->target_angle - current_heading;
            while (diff < -3.14159265f) diff += 6.2831853f;
            while (diff > 3.14159265f) diff -= 6.2831853f;

            if (diff < 0.08f && diff > -0.08f) {
                sm->state = FW_STATE_NAVIGATING;
                *out_vl = 0.15f;
                *out_vr = 0.15f;
            } else {
                float dir = (diff > 0.0f) ? 1.0f : -1.0f;
                *out_vl = -dir * SCAN_ROTATION_SPEED;
                *out_vr =  dir * SCAN_ROTATION_SPEED;
            }
            break;
        }
    }
}

#ifdef __cplusplus
}
#endif
#endif
)";

    std::cout << "[export_weights] Successfully generated " << header_path << " with custom hardware specifications.\n";
    return 0;
}