#pragma once

#include "utils/LogHistory.h"

// Set DEBUG=0 in build_flags to compile out serial logging.
#ifndef DEBUG
#define DEBUG 1
#endif

// Application logging: records in the web history and forwards to USB serial
// when a host is connected.
static inline void debug_log(const char* v) { logging::writeLine("%s", v); }
static inline void debug_log(int v) { logging::writeLine("%d", v); }
static inline void debug_log(long v) { logging::writeLine("%ld", v); }
static inline void debug_log(unsigned long v) { logging::writeLine("%lu", v); }
static inline void debug_log(float v) { logging::writeLine("%f", static_cast<double>(v)); }
static inline void debug_log(double v) { logging::writeLine("%f", v); }
static inline void debug_log(bool v) { logging::writeLine("%s", v ? "true" : "false"); }

#if DEBUG
#define DEBUG_PRINT(x) debug_log(x)
#define DEBUG_PRINTLN(x) debug_log(x)
#else
#define DEBUG_PRINT(x) ((void)0)
#define DEBUG_PRINTLN(x) ((void)0)
#endif
