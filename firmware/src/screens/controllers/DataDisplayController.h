#pragma once

#include "../BaseController.h"
#include "../../AppContextDecl.h"
#include "../../ITemperatureSensor.h"

class ITemperatureController;

class DataDisplayController : public BaseController {
public:
    explicit DataDisplayController(AppContext* ctx) : BaseController(ctx), _view(nullptr), _temperatureSensor(nullptr) {}
    const char* getScreenName() const override { return "DataDisplay"; }
    void beginImpl() override;
    bool update(bool forceRedraw = false) override;
private:
    DataDisplayView* _view;
    ITemperatureSensor* _temperatureSensor;
    uint32_t _lastUpdateTime = 0;
};
