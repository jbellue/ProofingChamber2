#include "BaseController.h"
#include "../AppContextDecl.h"

BaseController::BaseController(AppContext* ctx)
    : _ctx(ctx), _inputManager(nullptr), _nextScreen(nullptr) {
}

void BaseController::initializeInputManager() {
    _inputManager = (_ctx != nullptr) ? _ctx->input : nullptr;
    if (_inputManager) {
        _inputManager->resetEncoderPosition();
    }
}
