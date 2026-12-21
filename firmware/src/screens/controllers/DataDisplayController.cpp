#include "DataDisplayController.h"
#include "../views/DataDisplayView.h"
#include "DebugUtils.h"
#include "services/IStorage.h"
#include "StorageConstants.h"

void DataDisplayController::beginImpl() {
    DEBUG_PRINTLN("DataDisplayController::beginImpl called");
    initializeInputManager();

    AppContext* ctx = getContext();
    if (!ctx || !ctx->dataDisplayView || !ctx->input) {
        DEBUG_PRINTLN("DataDisplayController: missing view");
        return;
    }
    _view = ctx->dataDisplayView;
    _view->start();
    char buffer[50] = {0};
    services::IStorage* storage = ctx->storage;
    if (storage) {
        storage->getCharArray(storage::keys::TIMEZONE_KEY, buffer, sizeof(buffer));
        _view->drawTimeZone(buffer);
    }
    _view->sendBuffer();
    getInputManager()->slowTemperaturePolling(false);
}

bool DataDisplayController::update(bool forceRedraw) {
    IInputManager* input = getInputManager();
    if (!input || !_view) {
        return false;
    }

    // Return to previous screen on button press
    if (input->isButtonPressed()) {
        return false;
    }

    struct tm tm_now;
    getLocalTime(&tm_now);
    const time_t now = mktime(&tm_now);
    if (difftime(now, _lastUpdateTime) >= 1) {
        const float currentTemp = input->getTemperature();
        _lastUpdateTime = now;
        forceRedraw |= _view->drawTemperature(currentTemp);
        forceRedraw |= _view->drawTime(tm_now);
    }
    if (forceRedraw) {
        _view->sendBuffer();
    }
    return true;
}