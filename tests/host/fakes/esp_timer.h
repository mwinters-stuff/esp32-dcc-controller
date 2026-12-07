#pragma once

#include <cstdint>

namespace fake_timer {
inline int64_t now = 0;
}

inline int64_t esp_timer_get_time() { return fake_timer::now; }
