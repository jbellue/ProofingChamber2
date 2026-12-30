#pragma once

#include "../ConfirmController.h"
#include "../../AppContextDecl.h"
#include "../../services/IRebootService.h"

// Forward declarations
class IDisplayManager;
class RebootView;
class IInputManager;

class RebootController : public ConfirmController {
public:
    RebootController(AppContext* ctx);
    const char* getScreenName() const override { return "Reboot"; }
    bool update(bool forceRedraw = false) override;

private:
    RebootView* _view;
    services::IRebootService* _rebootService;

    void beginImpl() override;
    void drawConfirmation(bool onCancel) override;
};
