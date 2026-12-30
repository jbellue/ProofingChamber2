#pragma once

#include "../ConfirmController.h"
#include "../../AppContextDecl.h"

// Forward declarations
class IDisplayManager;
class ConfirmTimezoneView;
class IInputManager;

class ConfirmTimezoneController : public ConfirmController {
public:
    ConfirmTimezoneController(AppContext* ctx);
    const char* getScreenName() const override { return "ConfirmTimezone"; }
    bool update(bool forceRedraw = false) override;

    // Set the timezone info to confirm
    void setTimezoneInfo(const char* continent, const char* tzName, const char* posixString);

private:
    ConfirmTimezoneView* _view;
    const char* _timezoneDisplayName = nullptr;
    const char* _timezonePosixString = nullptr;
    const char* _timezoneContinentName = nullptr;

    void beginImpl() override;
    void drawConfirmation(bool onCancel) override;
};
