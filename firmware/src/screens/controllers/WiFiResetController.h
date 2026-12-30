#pragma once

#include "../ConfirmController.h"
#include "../../AppContextDecl.h"
#include "../../services/INetworkService.h"
#include "../../services/IRebootService.h"
#include "../../IInputManager.h"
#include "../views/WiFiResetView.h"

class WiFiResetController : public ConfirmController {
public:
    WiFiResetController(AppContext* ctx);
    const char* getScreenName() const override { return "WiFiReset"; }
    bool update(bool forceRedraw = false) override;
private:
    services::INetworkService* _networkService;
    services::IRebootService* _rebootService;
    WiFiResetView* _view;
    void beginImpl() override;
    void drawConfirmation(bool onCancel) override;
};
