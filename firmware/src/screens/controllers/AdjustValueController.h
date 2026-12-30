#pragma once

#include "../BaseController.h"
#include "../../IDisplayManager.h"
#include "../../IInputManager.h"
#include "../../services/IStorage.h"
#include "../../TemperatureLimits.h"

#include "../views/AdjustValueView.h"
#include "../../AppContextDecl.h"

class AdjustValueController : public BaseController {
public:
    AdjustValueController(AppContext* ctx);
    const char* getScreenName() const override { return "AdjustValue"; }
    void beginImpl() override;
    void prepare(const char* title, const temperature::LimitTarget& target);
    bool update(bool forceRedraw = false) override;
private:
    const char* _title;
    temperature::LimitTarget _target;
    bool _targetSet;
    int _partnerValue;
    uint8_t _valueY;
    int _currentValue;
    AdjustValueView* _view;
    services::IStorage* _storage;
};
