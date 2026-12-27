#include "DataDisplayController.h"
#include "../views/DataDisplayView.h"
#include "DebugUtils.h"
#include "services/IStorage.h"
#include "StorageConstants.h"
#include "../../utils/TimeUtils.h"

void DataDisplayController::beginImpl() {
    DEBUG_PRINTLN("DataDisplayController::beginImpl called");
    initializeInputManager();

    AppContext* ctx = getContext();
    if (!ctx || !ctx->dataDisplayView || !ctx->input || !ctx->temperatureSensor) {
        DEBUG_PRINTLN("DataDisplayController: missing view");
        return;
    }
    _view = ctx->dataDisplayView;
    _temperatureSensor = ctx->temperatureSensor;
    _view->start();
    char buffer[50] = {0};
    services::IStorage* storage = ctx->storage;
    if (storage) {
        storage->getCharArray(storage::keys::TIMEZONE_KEY, buffer, sizeof(buffer));
        _view->drawTimeZone(buffer);
    }
    flushDisplay();
    _temperatureSensor->setSlowPolling(false);
}

bool DataDisplayController::update(bool forceRedraw) {
    IInputManager* input = getInputManager();
    if (!input || !_view || !_temperatureSensor) {
        return false;
    }

    // Return to previous screen on button press
    if (input->isButtonPressed()) {
        return false;
    }

    const time_t now = timeutils::nowEpoch();
    if (difftime(now, _lastUpdateTime) >= 1) {
        const float currentTemp = _temperatureSensor->getTemperature();
        _lastUpdateTime = now;
        forceRedraw |= _view->drawTemperature(currentTemp);
        struct tm tm_now = {};
        if (timeutils::nowLocal(tm_now)) {
            forceRedraw |= _view->drawTime(tm_now);
        }
    }
    if (forceRedraw) {
        flushDisplay();
    }
    return true;
}