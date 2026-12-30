#pragma once

#include "../ConfirmController.h"
#include "../../AppContextDecl.h"

// Forward declarations
class IDisplayManager;
class PowerOffView;
class IInputManager;

class PowerOffController : public ConfirmController {
public:
    PowerOffController(AppContext* ctx);
    const char* getScreenName() const override { return "PowerOff"; }
    bool update(bool forceRedraw = false) override;

private:
    PowerOffView* _view;

    void beginImpl() override;
    void performPowerOff();
    void drawConfirmation(bool onCancel) override;
};
