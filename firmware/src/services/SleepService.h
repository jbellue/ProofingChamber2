#pragma once

#include "../AppContextDecl.h"

namespace services {

// Drive the chamber outputs to a safe state and enter deep sleep.
//
// The encoder button is the wake source. On the ESP32-C3 only the RTC-capable
// GPIOs (0-5) can wake the chip from deep sleep; the encoder CLK/DT lines are
// wired to GPIO6/7, so rotating the encoder cannot wake it.
void enterDeepSleep(AppContext* ctx);

} // namespace services
