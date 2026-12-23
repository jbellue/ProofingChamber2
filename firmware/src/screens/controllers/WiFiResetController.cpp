#include "WiFiResetController.h"
#include "../views/WiFiResetView.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

WiFiResetController::WiFiResetController(AppContext* ctx)
    : ConfirmController(ctx), _networkService(nullptr), _rebootService(nullptr), _view(nullptr) {}

void WiFiResetController::beginImpl() {
    initializeInputManager();
    AppContext* ctx = getContext();
    if (ctx) {
        if (!_networkService) _networkService = ctx->networkService;
        if (!_rebootService) _rebootService = ctx->rebootService;
        if (!_view) _view = ctx->wifiResetView;
    }
    resetConfirmation();
    _view->start();
}

bool WiFiResetController::update(bool forceRedraw) {
    IInputManager* inputManager = getInputManager();
    bool redraw = forceRedraw;
    if (handleConfirmationInput(inputManager)) {
        redraw = true;
    }
    if (redraw) {
        flushDisplay();
    }
    if (inputManager->isButtonPressed()) {
        if (isCancelSelected()) {
            return false;
        }
        _networkService->resetSettings();
        _view->showResetMessage();
        vTaskDelay(pdMS_TO_TICKS(2000));
        _rebootService->reboot();
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    return true;
}

void WiFiResetController::drawConfirmation(bool onCancel) {
    _view->drawButtons(onCancel);
}
