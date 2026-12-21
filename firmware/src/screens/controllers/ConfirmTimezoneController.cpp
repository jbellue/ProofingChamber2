#include "ConfirmTimezoneController.h"
#include "../views/ConfirmTimezoneView.h"
#include "../../DebugUtils.h"
#include "../../services/IStorage.h"
#include "../../services/INetworkService.h"
#include "../../screens/Menu.h"
#include "../../MenuItems.h"
#include <StorageConstants.h>
#include <cstdio>

ConfirmTimezoneController::ConfirmTimezoneController(AppContext* ctx)
    : ConfirmController(ctx), _view(nullptr) {}

void ConfirmTimezoneController::setTimezoneInfo(const char* continent, const char* tzName, const char* posixString) {
    _timezoneContinentName = continent;
    _timezoneDisplayName = tzName;
    _timezonePosixString = posixString;
}

void ConfirmTimezoneController::beginImpl() {
    initializeInputManager();
    AppContext* ctx = getContext();
    if (ctx) {
        _view = ctx->confirmTimezoneView;
    }
    resetConfirmation();
    
    if (_view && _timezoneDisplayName) {
        _view->setTimezone(_timezoneContinentName, _timezoneDisplayName);
        _view->start();
        flushDisplay();
    }
}

bool ConfirmTimezoneController::update(bool shouldRedraw) {
    IInputManager* inputManager = getInputManager();
    if (handleConfirmationInput(inputManager)) {
        flushDisplay();
    }
    if (inputManager->isButtonPressed()) {
        if (isCancelSelected()) {
            // Return to previous menu
            return false;
        }
        // Confirm timezone selection
        AppContext* ctx = getContext();
        if (ctx && ctx->storage && _timezonePosixString) {
            ctx->storage->setCharArray(storage::keys::TIMEZONE_KEY, _timezonePosixString);
            if (_timezoneContinentName && _timezoneDisplayName) {
                char timezoneName[128];
                snprintf(timezoneName, sizeof(timezoneName), "%s/%s",
                         _timezoneContinentName, _timezoneDisplayName);
                ctx->storage->setCharArray(storage::keys::TIMEZONE_NAME_KEY, timezoneName);
            }
            DEBUG_PRINT("Timezone confirmed and saved: ");
            DEBUG_PRINTLN(_timezonePosixString);
            
            // Apply the timezone change immediately without requiring a reboot
            if (ctx->networkService) {
                ctx->networkService->configureNtp(_timezonePosixString);
                DEBUG_PRINTLN("Timezone applied immediately");
            }
            // Refresh menu icons to reflect the new selection
            refreshTimezoneSelectionIcons(ctx);
        }
        // Return to Advanced settings menu
        BaseController* next = getNextScreen();
        Menu* menu = static_cast<Menu*>(next);
        if (menu) {
            menu->setCurrentMenu(moreSettingsMenu);
        }
        // Finish this screen to trigger transition
        return false;
    }
    return true;
}

void ConfirmTimezoneController::drawConfirmation(bool onCancel) {
    _view->drawButtons(onCancel);
}
