#include "ScreensManager.h"
#include "DebugUtils.h"
#include <cstdio>

ScreensManager::ScreensManager() : activeScreen(nullptr) {}

void ScreensManager::setActiveScreen(BaseController* screen) {
    activeScreen = screen;
    if (activeScreen) {
        activeScreen->begin();
    }
}

void ScreensManager::update() {
    if (activeScreen) {
        if (!activeScreen->update(false)) {
            BaseController* finished = activeScreen;
            BaseController* next = finished->getNextScreen();
            char message[128];
            snprintf(message, sizeof(message), "ScreensManager: %s finished -> %s",
                     finished->getScreenName(),
                     next ? next->getScreenName() : "(none)");
            DEBUG_PRINTLN(message);
            activeScreen = next;
            if (activeScreen) {
                activeScreen->begin();
                activeScreen->update(true);
            }
        }
    }
}

bool ScreensManager::isScreenActive() const {
    return activeScreen != nullptr;
}
