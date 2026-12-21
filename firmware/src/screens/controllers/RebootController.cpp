#include "RebootController.h"
#include "../views/RebootView.h"
#include "../../DebugUtils.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

RebootController::RebootController(AppContext* ctx)
    : ConfirmController(ctx), _view(nullptr), _rebootService(nullptr) {}


void RebootController::beginImpl() {
    initializeInputManager();
    AppContext* ctx = getContext();
    if (ctx) {
        _rebootService = ctx->rebootService;
        _view = ctx->rebootView;
    }
    resetConfirmation();
    _view->start();
    flushDisplay();
}

bool RebootController::update(bool shouldRedraw) {
    IInputManager* inputManager = getInputManager();
    if (handleConfirmationInput(inputManager)) {
        flushDisplay();
    }
    if (inputManager->isButtonPressed()) {
        if (isCancelSelected()) {
            return false;
        }
        if (_rebootService) {
            DEBUG_PRINTLN("RebootController: invoking reboot service");
            _rebootService->reboot();
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    return true;
}

void RebootController::drawConfirmation(bool onCancel) {
    _view->drawButtons(onCancel);
}

