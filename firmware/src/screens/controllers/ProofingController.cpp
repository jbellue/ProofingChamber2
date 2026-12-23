#include "ProofingController.h"
#include "../../DebugUtils.h"
#include "../../icons.h"
#include "../views/ProofingView.h"
#include "../../ITemperatureController.h"
#include "../Menu.h"
#include "../../services/IWebServerService.h"
#include "../../utils/TimeUtils.h"

ProofingController::ProofingController(AppContext* ctx)
    : BaseController(ctx), _view(nullptr), _startTime(0),
      _lastTemperatureUpdate(0), _lastGraphUpdate(0),
      _temperatureSensor(nullptr), _temperatureController(nullptr)
{}

void ProofingController::beginImpl() {
    initializeInputManager();
    
    AppContext* ctx = getContext();
    if (!ctx || !ctx->tempController || !ctx->temperatureSensor || !ctx->proofingView || !ctx->input) {
        DEBUG_PRINTLN("ProofingController: missing dependency");
        return;
    }
    _temperatureSensor = ctx->temperatureSensor;
    _temperatureController = ctx->tempController;
    _view = ctx->proofingView;
    
    // Only set start time if not already set (e.g. re-entering the screen).
    if (_startTime == 0) {
        _startTime = timeutils::nowEpoch();
    }
    
    _temperatureSensor->setSlowPolling(false);

    // Only set heating mode if not already set.
    if (_temperatureController->getMode() != ITemperatureController::HEATING) {
        _temperatureController->setMode(ITemperatureController::HEATING);
    }
    
    _temperatureGraph.configure(30, 15, -5.0, 60.0, true);
    _view->start(_temperatureSensor->getTemperature(), _temperatureGraph);
}

bool ProofingController::update(bool shouldRedraw) {
    IInputManager* inputManager = getInputManager();
    if (!inputManager || !_view || !_temperatureController || !_temperatureSensor) {
        return false;
    }
    if (inputManager->isButtonPressed()) {
        _temperatureSensor->setSlowPolling(true);
        _temperatureController->setMode(ITemperatureController::OFF);
        _view->reset();
        _startTime = 0; // Reset when exiting
        
        // The screen manager will begin the menu controller.
        setNextScreen(getContext()->menu);
        return false;
    }

    const time_t now_time = timeutils::nowEpoch();

    // Force update on first draw or when enough time has passed
    if (shouldRedraw || difftime(now_time, _lastTemperatureUpdate) >= 1) {
        _lastTemperatureUpdate = now_time;
        const float currentTemp = _temperatureSensor->getTemperature();
        _temperatureGraph.addValueToAverage(currentTemp);
        shouldRedraw |= _view->drawTemperature(currentTemp);
        _temperatureController->update(currentTemp);

        if (shouldRedraw || difftime(now_time, _lastGraphUpdate) >= 10) {
            _temperatureGraph.commitAverage(currentTemp);
            _lastGraphUpdate = now_time;
            _view->drawGraph(_temperatureGraph);
            shouldRedraw = true;
        }
    }

    shouldRedraw |= _view->drawIcons(OptionalBool(_temperatureController->isHeating()));
    shouldRedraw |= _view->drawTime(difftime(now_time, _startTime));

    if (shouldRedraw) {
        flushDisplay();
    }
    return true;
}
