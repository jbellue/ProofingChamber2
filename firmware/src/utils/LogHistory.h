#pragma once

#include <stddef.h>
#include <stdint.h>

namespace logging {

constexpr size_t kLogLineCount = 32;
constexpr size_t kLogLineLength = 128;
// Worst case: every line is full, plus a newline for each, plus a terminator.
constexpr size_t kLogTailSize = kLogLineCount * (kLogLineLength + 1) + 1;
// Sequence-prefixed records used by the live WebSocket stream.
constexpr size_t kLogSequenceDigits = 10;  // UINT32_MAX
constexpr size_t kLogRecordOverhead = kLogSequenceDigits + 2;  // tab and newline
constexpr size_t kLogRecordsSize =
    kLogLineCount * (kLogLineLength + kLogRecordOverhead) + 1;

// Enable the logger and install the ESP-IDF log hook once. Call after serial
// setup so application logs can also be forwarded to a connected USB host.
void begin();

// Format an application log line, append it to the history and forward it to
// USB serial if a host is connected. The line uses the same
// "level (uptime) tag: message" shape as ESP-IDF logs.
void writeLine(const char* format, ...);

// Monotonic counter that increases whenever a line is added to the history.
uint32_t latestSequence();

// Copy records newer than afterSequence as "<sequence>\t<line>\n" entries.
// lastIncludedSequence receives the sequence of the newest record included, or
// afterSequence if the output is empty. Returns bytes written.
size_t readRecords(uint32_t afterSequence, char* output, size_t outputSize,
                   uint32_t* lastIncludedSequence);

// Copy the most recent log lines to output, oldest first, each followed by a
// newline and the whole buffer NUL-terminated. If output is too small, the
// oldest lines are omitted. Returns the number of bytes written, excluding the
// terminator. lastSequence receives the sequence of the newest included line.
size_t readTail(char* output, size_t outputSize, uint32_t* lastSequence = nullptr);

}  // namespace logging
