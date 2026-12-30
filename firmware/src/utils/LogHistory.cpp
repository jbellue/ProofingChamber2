#include "LogHistory.h"

#include <Arduino.h>
#include <esp_log.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {

constexpr size_t kCaptureLength = 256;
constexpr size_t kWriteLineLength = 256;
constexpr char kApplicationLogTag[] = "Proofi";

struct LogHistory {
    char lines[logging::kLogLineCount][logging::kLogLineLength + 1];
    uint32_t sequences[logging::kLogLineCount];
    size_t next = 0;
    size_t count = 0;
    uint32_t sequence = 0;
};

LogHistory gHistory;
portMUX_TYPE gHistoryLock = portMUX_INITIALIZER_UNLOCKED;
vprintf_like_t gPreviousVprintf = nullptr;
bool gHookInstalled = false;

char* lineAt(const size_t index) {
    return gHistory.lines[index];
}

size_t oldestLineIndex() {
    return (gHistory.next + logging::kLogLineCount - gHistory.count) %
           logging::kLogLineCount;
}

void storeLineLocked(const char* start, size_t length) {
    if (length > 0 && start[length - 1] == '\r') {
        --length;
    }
    if (length == 0) {
        return;
    }
    if (length > logging::kLogLineLength) {
        length = logging::kLogLineLength;
    }

    const size_t index = gHistory.next;
    char* destination = lineAt(index);
    memcpy(destination, start, length);
    destination[length] = '\0';
    gHistory.sequences[index] = ++gHistory.sequence;
    gHistory.next = (gHistory.next + 1) % logging::kLogLineCount;
    if (gHistory.count < logging::kLogLineCount) {
        ++gHistory.count;
    }
}

void appendText(const char* text) {
    if (!text) {
        return;
    }

    portENTER_CRITICAL(&gHistoryLock);
    const char* start = text;
    while (true) {
        const char* end = start;
        while (*end != '\0' && *end != '\n') {
            ++end;
        }
        storeLineLocked(start, static_cast<size_t>(end - start));
        if (*end == '\0') {
            break;
        }
        start = end + 1;
        if (*start == '\0') {
            break;
        }
    }
    portEXIT_CRITICAL(&gHistoryLock);
}

int captureVprintf(const char* format, va_list args) {
    char text[kCaptureLength];
    va_list copy;
    va_copy(copy, args);
    const int formatted = vsnprintf(text, sizeof(text), format, copy);
    va_end(copy);

    const int result = gPreviousVprintf ? gPreviousVprintf(format, args) : vprintf(format, args);
    if (formatted > 0) {
        appendText(text);
    }
    return result;
}

}  // namespace

namespace logging {

void begin() {
    if (gHookInstalled) {
        return;
    }
    gHookInstalled = true;
    gPreviousVprintf = esp_log_set_vprintf(captureVprintf);
}

void writeLine(const char* format, ...) {
    // Global constructors can log before Arduino has initialized the console.
    // Drop those few messages rather than touching UART/interrupt state early.
    if (!gHookInstalled || !format) {
        return;
    }

    char line[kWriteLineLength];
    const int prefixLength = snprintf(
        line, sizeof(line), "I (%lu) %s: ",
        static_cast<unsigned long>(esp_log_timestamp()), kApplicationLogTag);
    if (prefixLength <= 0 || static_cast<size_t>(prefixLength) >= sizeof(line)) {
        return;
    }

    va_list args;
    va_start(args, format);
    const int messageLength =
        vsnprintf(line + prefixLength, sizeof(line) - prefixLength, format, args);
    va_end(args);
    if (messageLength < 0) {
        return;
    }

    size_t lineLength = static_cast<size_t>(prefixLength) + static_cast<size_t>(messageLength);
    if (lineLength >= sizeof(line) - 1) {
        lineLength = sizeof(line) - 2;
    }
    line[lineLength++] = '\n';
    line[lineLength] = '\0';

    appendText(line);
    // The ESP log hook and libc vprintf both use a va_list. Write to the USB
    // serial port directly; only do so when a host is actually connected.
    if (Serial) {
        Serial.write(reinterpret_cast<const uint8_t*>(line), lineLength);
    }
}

uint32_t latestSequence() {
    portENTER_CRITICAL(&gHistoryLock);
    const uint32_t sequence = gHistory.sequence;
    portEXIT_CRITICAL(&gHistoryLock);
    return sequence;
}

size_t readRecords(const uint32_t afterSequence, char* output, const size_t outputSize,
                   uint32_t* lastIncludedSequence) {
    if (lastIncludedSequence) {
        *lastIncludedSequence = afterSequence;
    }
    if (!output || outputSize == 0) {
        return 0;
    }

    portENTER_CRITICAL(&gHistoryLock);
    const size_t oldest = oldestLineIndex();
    size_t written = 0;
    uint32_t lastIncluded = afterSequence;
    output[0] = '\0';

    for (size_t i = 0; i < gHistory.count; ++i) {
        const size_t index = (oldest + i) % kLogLineCount;
        const uint32_t sequence = gHistory.sequences[index];
        if (sequence <= afterSequence) {
            continue;
        }

        char header[kLogSequenceDigits + 2];
        const int headerLength = snprintf(header, sizeof(header), "%lu\t",
                                          static_cast<unsigned long>(sequence));
        if (headerLength <= 0 || static_cast<size_t>(headerLength) >= sizeof(header)) {
            break;
        }

        const char* line = lineAt(index);
        const size_t lineLength = strlen(line);
        const size_t needed = static_cast<size_t>(headerLength) + lineLength + 1;
        if (needed > outputSize - 1 - written) {
            break;
        }

        memcpy(output + written, header, static_cast<size_t>(headerLength));
        written += static_cast<size_t>(headerLength);
        memcpy(output + written, line, lineLength);
        written += lineLength;
        output[written++] = '\n';
        lastIncluded = sequence;
    }
    output[written] = '\0';
    portEXIT_CRITICAL(&gHistoryLock);

    if (lastIncludedSequence) {
        *lastIncludedSequence = lastIncluded;
    }
    return written;
}

size_t readTail(char* output, const size_t outputSize, uint32_t* lastSequence) {
    if (!output || outputSize == 0) {
        if (lastSequence) {
            *lastSequence = 0;
        }
        return 0;
    }

    portENTER_CRITICAL(&gHistoryLock);
    const size_t capacity = outputSize - 1;
    const size_t oldest = oldestLineIndex();
    size_t first = 0;
    size_t bytes = 0;

    for (size_t i = 0; i < gHistory.count; ++i) {
        bytes += strlen(lineAt((oldest + i) % kLogLineCount)) + 1;
    }
    while (first < gHistory.count && bytes > capacity) {
        bytes -= strlen(lineAt((oldest + first) % kLogLineCount)) + 1;
        ++first;
    }

    size_t written = 0;
    uint32_t lastIncluded = 0;
    for (size_t i = first; i < gHistory.count; ++i) {
        const size_t index = (oldest + i) % kLogLineCount;
        const char* line = lineAt(index);
        const size_t lineLength = strlen(line);
        memcpy(output + written, line, lineLength);
        written += lineLength;
        output[written++] = '\n';
        lastIncluded = gHistory.sequences[index];
    }
    output[written] = '\0';
    portEXIT_CRITICAL(&gHistoryLock);
    if (lastSequence) {
        *lastSequence = lastIncluded;
    }
    return written;
}

}  // namespace logging
