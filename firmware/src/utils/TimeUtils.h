#pragma once

#include <Arduino.h>
#include <ctime>

namespace timeutils {

inline time_t nowEpoch() {
    return time(nullptr);
}

inline bool nowLocal(struct tm& out) {
    return getLocalTime(&out);
}

}  // namespace timeutils
