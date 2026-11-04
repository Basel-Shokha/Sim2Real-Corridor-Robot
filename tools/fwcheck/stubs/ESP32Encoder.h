#pragma once
#include <cstdint>
enum class puType { up, down, none };
struct ESP32Encoder { static puType useInternalWeakPullResistors; void attachFullQuad(int, int) {} int64_t getCount() { return 0; } void clearCount() {} };
