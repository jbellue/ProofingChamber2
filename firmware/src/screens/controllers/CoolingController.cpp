#include "CoolingController.h"
#include "DebugUtils.h"
#include "../views/CoolingView.h"
#include "../../services/IWebServerService.h"
#include "../../utils/TimeUtils.h"

CoolingController::CoolingController(AppContext* ctx)
    : BaseController(ctx), _view(nullptr), _temperatureSensor(nullptr),
      _temperatureController(nullptr), _endTime(0), _lastUpdateTime(0),
      _lastGraphUpdate(0), _onCancelButton(true), _timeCalculator(nullptr),
      _proofingController(nullptr), _menuScreen(nullptr) {}

void CoolingController::beginImpl() {
    initializeInputManager();
    
    AppContext* ctx = getContext();
    if (!ctx || !ctx->tempController || !ctx->temperatureSensor || !ctx->coolingView || !ctx->input) {
        DEBUG_PRINTLN("CoolingController: missing dependency");
        return;
    }
    if (!_temperatureSensor) _temperatureSensor = ctx->temperatureSensor;
    if (!_temperatureController) _temperatureController = ctx->tempController;
    if (!_view) _view = ctx->coolingView;
    
    _temperatureSensor->setSlowPolling(false);
    // Only use the time calculator if _endTime has not already been set.
    if (_endTime == 0) {
        _endTime = _timeCalculator ? _timeCalculator() : 0;
    }
    _lastUpdateTime = 0;
    _lastGraphUpdate = 0;
    _onCancelButton = true;
    _temperatureController->setMode(ITemperatureController::COOLING);
    _temperatureGraph.configure(30, 15, -5.0, 60.0, true);
    _view->start(_endTime, _onCancelButton, _temperatureGraph);
}

bool CoolingController::update(bool shouldRedraw) {
    IInputManager* inputManager = getInputManager();
    if (!inputManager || !_view || !_temperatureController || !_temperatureSensor) {
        return false;
    }
    const time_t now = timeutils::nowEpoch();

    // Don't recalculate _endTime on force redraw - it's already set in beginImpl()
    // Force redraw should just refresh display, not change state
    const bool timesUp = now >= _endTime;
    if (inputManager->isButtonPressed() || timesUp) {
        _temperatureSensor->setSlowPolling(true);
        _temperatureController->setMode(ITemperatureController::OFF);
        _endTime = 0; // Reset when exiting
        bool goingToProofScreen = !_onCancelButton || timesUp;
        
        // Notify web that cooling has stopped
        AppContext* ctx = getContext();
        if (ctx && ctx->webServerService) {
            ctx->webServerService->notifyStateChange();
        }
        
        if (goingToProofScreen && _proofingController) {
            // The screen manager will begin the proofing controller.
            setNextScreen(_proofingController);
        } else {
            setNextScreen(_menuScreen);
        }
        return false;
    }
    // Force update on first draw or when enough time has passed
    if (shouldRedraw || difftime(now, _lastUpdateTime) >= 1) {
        const float currentTemp = _temperatureSensor->getTemperature();
        _temperatureGraph.addValueToAverage(currentTemp);
        shouldRedraw |= _view->drawTemperature(currentTemp);
        _temperatureController->update(currentTemp);
        shouldRedraw |= _view->drawTime(difftime(_endTime, now));
        _lastUpdateTime = now;
        if (shouldRedraw || difftime(now, _lastGraphUpdate) >= 10.0) {
            _temperatureGraph.commitAverage(currentTemp);
            _lastGraphUpdate = now;
            _view->drawGraph(_temperatureGraph);
            shouldRedraw = true;
        }
    }

    shouldRedraw |= _view->drawIcons(OptionalBool(_temperatureController->isCooling()));

    auto encoderDirection = inputManager->getEncoderDirection();
    if (encoderDirection != IInputManager::EncoderDirection::None) {
        _onCancelButton = !_onCancelButton;
        _view->drawButtons(_onCancelButton);
        shouldRedraw = true;
    }

    if (shouldRedraw) {
        flushDisplay();
    }
    return true;
}


void CoolingController::prepare(TimeCalculatorCallback callback, BaseController* proofingController, BaseController* menuScreen) {
    _timeCalculator = callback;
    _proofingController = proofingController;
    _menuScreen = menuScreen;
}
