#include "AdjustValueController.h"
#include "../views/AdjustValueView.h"
#include "../../ITemperatureController.h"
#include "DebugUtils.h"
#include "icons.h"

AdjustValueController::AdjustValueController(AppContext* ctx) :
    BaseController(ctx),
    _title(nullptr),
    _target{},
    _targetSet(false),
    _partnerValue(0),
    _valueY(0),
    _currentValue(0),
    _view(nullptr),
    _storage(nullptr)
{}

void AdjustValueController::prepare(const char* title, const temperature::LimitTarget& target) {
    _title = title;
    _target = target;
    _targetSet = true;
}

void AdjustValueController::beginImpl() {
    initializeInputManager();
    
    AppContext* ctx = getContext();
    if (!ctx || !ctx->adjustValueView || !_targetSet) {
        DEBUG_PRINTLN("AdjustValue: missing view or limit target");
        return;
    }
    _storage = ctx->storage;
    _view = ctx->adjustValueView;
    
    if (_storage) {
        _currentValue = _storage->getInt(_target.key, _target.defaultValue);
        _partnerValue = _storage->getInt(_target.partnerKey, _target.partnerDefault);
    } else {
        _currentValue = _target.defaultValue;
        _partnerValue = _target.partnerDefault;
    }

    if (!temperature::isValidTargetPair(_target, _currentValue, _partnerValue)) {
        _currentValue = _target.defaultValue;
        _partnerValue = _target.partnerDefault;
    }
    _currentValue = temperature::clampLimitWithPartner(_currentValue, _target, _partnerValue);

    _valueY = _view->start(_title, _currentValue);
}

bool AdjustValueController::update(bool shouldRedraw) {
    IInputManager* inputManager = getInputManager();
    if (!inputManager || !_view) {
        return false;
    }
    // Handle encoder button press to confirm and save
    if (inputManager->isButtonPressed()) {
        DEBUG_PRINTLN("AdjustValue: Button pressed, saving value.");
        if (_storage) {
            _storage->setInt(_target.key, _currentValue);
        }
        // Apply the new limit immediately instead of waiting for a mode change.
        AppContext* ctx = getContext();
        if (ctx && ctx->tempController) {
            ctx->tempController->reloadSettings();
        }
        DEBUG_PRINTLN("AdjustValue: Value saved, exiting screen.");
        return false;
    }
    // Handle encoder rotation
    const auto encoderDirection = inputManager->getEncoderDirection();
    if (shouldRedraw || encoderDirection != IInputManager::EncoderDirection::None) {
        int proposedValue = _currentValue;
        if (encoderDirection == IInputManager::EncoderDirection::Clockwise) {
            proposedValue += 1;
        } else if (encoderDirection == IInputManager::EncoderDirection::CounterClockwise) {
            proposedValue -= 1;
        }
        proposedValue = temperature::clampLimitWithPartner(proposedValue, _target, _partnerValue);
        if (proposedValue != _currentValue) {
            _currentValue = proposedValue;
            shouldRedraw = true;
        }
        shouldRedraw |= _view->drawValue(_currentValue, _valueY);
    }
    if (shouldRedraw) {
        flushDisplay();
    }
    return true;
}
