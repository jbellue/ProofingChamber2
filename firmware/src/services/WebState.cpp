#include "WebState.h"

#include <cstdio>

namespace services {

size_t formatWebStateJson(char* buffer, const size_t bufferSize, const WebState& state) {
    if (!buffer || bufferSize == 0) {
        return 0;
    }

    int written = snprintf(buffer, bufferSize,
                           "{\"temperature\":%.1f,\"mode\":\"%s\",\"screenName\":\"%s\"",
                           state.temperature, state.mode, state.screenName);
    if (written < 0 || static_cast<size_t>(written) >= bufferSize) {
        return 0;
    }

    if (state.proofingStartTime > 0) {
        const int added = snprintf(buffer + written, bufferSize - written,
                                   ",\"proofingStartTime\":%ld",
                                   static_cast<long>(state.proofingStartTime));
        if (added < 0 || static_cast<size_t>(written + added) >= bufferSize) {
            return 0;
        }
        written += added;
    }

    if (state.coolingEndTime > 0) {
        const int added = snprintf(buffer + written, bufferSize - written,
                                   ",\"coolingEndTime\":%ld",
                                   static_cast<long>(state.coolingEndTime));
        if (added < 0 || static_cast<size_t>(written + added) >= bufferSize) {
            return 0;
        }
        written += added;
    }

    const int added = snprintf(buffer + written, bufferSize - written, "}");
    if (added < 0 || static_cast<size_t>(written + added) >= bufferSize) {
        return 0;
    }
    return static_cast<size_t>(written + added);
}

}  // namespace services
