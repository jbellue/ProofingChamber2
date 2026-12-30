#include "PowerOffController.h"
#include "../views/PowerOffView.h"
#include "../../DebugUtils.h"
#include "../../services/SleepService.h"

PowerOffController::PowerOffController(AppContext* ctx)
    : ConfirmController(ctx), _view(nullptr) {}


void PowerOffController::beginImpl() {
    initializeInputManager();
    AppContext* ctx = getContext();
    if (ctx) {
        _view = ctx->powerOffView;
    }
    resetConfirmation();
    _view->start();
    flushDisplay();
}

bool PowerOffController::update(bool shouldRedraw) {
    IInputManager* inputManager = getInputManager();
    if (handleConfirmationInput(inputManager)) {
        flushDisplay();
    }
    if (inputManager->isButtonPressed()) {
        if (isCancelSelected()) {
            return false;
        }
        performPowerOff();
        // Should not reach here after deep sleep
    }
    return true;
}

void PowerOffController::drawConfirmation(bool onCancel) {
    _view->drawButtons(onCancel);
}

void PowerOffController::performPowerOff() {
    DEBUG_PRINTLN("PowerOffController: Powering off system");
    services::enterDeepSleep(getContext());
}
