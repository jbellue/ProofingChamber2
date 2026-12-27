#pragma once

#include <stddef.h>
#include <time.h>

namespace services {

struct WebState {
    float temperature = -999.0f;
    const char* mode = "off";
    const char* screenName = "";
    time_t proofingStartTime = 0;
    time_t coolingEndTime = 0;
};

// Format the state as the JSON payload consumed by the web page. Returns the
// number of bytes written (excluding the terminator), or 0 on overflow.
size_t formatWebStateJson(char* buffer, size_t bufferSize, const WebState& state);

}  // namespace services
