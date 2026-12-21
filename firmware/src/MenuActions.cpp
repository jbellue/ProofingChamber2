#include "SimpleTime.h"
#include "MenuActions.h"
#include "MenuItems.h"
#include "DebugUtils.h"
#include "screens/controllers/AdjustTimeController.h"
#include "screens/Menu.h"
#include "Timezones.h"
#include "TimezoneHelpers.h"
#include "StorageConstants.h"
#include "utils/TimeUtils.h"

// Static member definitions
SimpleTime MenuActions::s_proofInTime(0, 0, 0);
SimpleTime MenuActions::s_proofAtTime(0, 0, 0);

MenuActions::MenuActions(AppContext* ctx) :
    _ctx(ctx),
    _adjustTimeController(ctx ? ctx->adjustTimeController : nullptr),
    _adjustValueController(ctx ? ctx->adjustValueController : nullptr),
    _proofingController(ctx ? ctx->proofingController : nullptr),
    _coolingController(ctx ? ctx->coolingController : nullptr),
    _wifiResetController(ctx ? ctx->wifiResetController : nullptr),
    _rebootController(ctx ? ctx->rebootController : nullptr),
    _powerOffController(ctx ? ctx->powerOffController : nullptr),
    _dataDisplayController(ctx ? ctx->dataDisplayController : nullptr),
    _confirmTimezoneController(ctx ? ctx->confirmTimezoneController : nullptr)
{}

BaseController* MenuActions::currentMenuScreen() const {
    if (!_ctx || !_ctx->screens) {
        return nullptr;
    }
    return _ctx->screens->getActiveScreen();
}

void MenuActions::navigateTo(BaseController* target) {
    BaseController* menu = currentMenuScreen();
    if (!menu || !target) {
        return;
    }
    menu->setNextScreen(target);
    target->setNextScreen(menu);
}

void MenuActions::prepareValueAdjust(const char* title, const temperature::LimitTarget& target) {
    if (!_adjustValueController) {
        return;
    }
    _adjustValueController->prepare(title, target);
    navigateTo(_adjustValueController);
}

void MenuActions::proofNowAction() {
    if (!_proofingController) return;
    navigateTo(_proofingController);
}

void MenuActions::proofInAction() {
    BaseController* menu = currentMenuScreen();
    if (!menu || !_adjustTimeController || !_coolingController) return;
    menu->setNextScreen(_adjustTimeController);

    // Prepare screens for deferred begin via ScreensManager
    _coolingController->prepare(&calculateProofInEndTime, _proofingController, menu);
    SimpleTime startTime(0, 0, 0);
    _adjustTimeController->prepare("Pousser dans...", _coolingController, menu, startTime, TimeMode::ProofIn);
}

void MenuActions::proofAtAction() {
    BaseController* menu = currentMenuScreen();
    if (!menu || !_adjustTimeController || !_coolingController) return;
    menu->setNextScreen(_adjustTimeController);

    SimpleTime startTime(0, 0, 0);
    struct tm timeinfo = {};
    if (timeutils::nowLocal(timeinfo)) {
        startTime.hours = timeinfo.tm_hour;
        startTime.minutes = timeinfo.tm_min;
    } else {
        DEBUG_PRINTLN("Failed to obtain time, defaulting to 0:00");
    }
    
    _coolingController->prepare(&calculateProofAtEndTime, _proofingController, menu);
    _adjustTimeController->prepare("Pousser \xC3\xA0...", _coolingController, menu, startTime, TimeMode::ProofAt);
}

void MenuActions::adjustHotLowerLimit() {
    prepareValueAdjust("Limite basse\n" "de chauffe", temperature::heatingLowerTarget());
}

void MenuActions::adjustHotHigherLimit() {
    prepareValueAdjust("Limite haute\n" "de chauffe", temperature::heatingUpperTarget());
}

void MenuActions::adjustColdLowerLimit() {
    prepareValueAdjust("Limite basse\n" "de froid", temperature::coolingLowerTarget());
}

void MenuActions::adjustColdHigherLimit() {
    prepareValueAdjust("Limite haute\n" "de froid", temperature::coolingUpperTarget());
}

void MenuActions::resetWiFiAndReboot() {
    if (!_wifiResetController) return;
    navigateTo(_wifiResetController);
}

void MenuActions::reboot() {
    if (!_rebootController) return;
    navigateTo(_rebootController);
}

void MenuActions::powerOff() {
    if (!_powerOffController) return;
    navigateTo(_powerOffController);
}

void MenuActions::showDataDisplay() {
    if (!_dataDisplayController) return;
    navigateTo(_dataDisplayController);
}

// Static callback functions for time calculations
time_t MenuActions::calculateProofInEndTime() {
    // Convert stored time to seconds delay from now
    const time_t nowTime = timeutils::nowEpoch();
    const time_t delayInSeconds =
        s_proofInTime.days * 86400 +
        s_proofInTime.hours * 3600 +
        s_proofInTime.minutes * 60;
    return nowTime + delayInSeconds;
}

time_t MenuActions::calculateProofAtEndTime() {
    // Convert stored time to target time_t
    struct tm targetTime = {};
    if (!timeutils::nowLocal(targetTime)) {
        DEBUG_PRINTLN("Clock not synchronized - cannot schedule proof-at");
        return 0;
    }

    targetTime.tm_mday += s_proofAtTime.days;
    targetTime.tm_hour = s_proofAtTime.hours;
    targetTime.tm_min = s_proofAtTime.minutes;
    targetTime.tm_sec = 0;
    // Normalize date in case of overflow
    return mktime(&targetTime);
}

void MenuActions::selectTimezoneByData() {
    if (!_menu) {
        DEBUG_PRINTLN("Menu context not set");
        return;
    }
    
    // Get the current menu and selected index
    Menu::MenuItem* currentMenu = _menu->getCurrentMenu();
    uint8_t selectedIndex = _menu->getCurrentMenuIndex();
    
    if (!currentMenu) {
        DEBUG_PRINTLN("Invalid menu context");
        return;
    }
    
    // Find which continent menu we're in by matching the pointer
    int continentIndex = -1;
    int continentCount = timezones::getContinentCount();
    
    for (int c = 0; c < continentCount; c++) {
        if (timezoneMenu && timezoneMenu[c].subMenu == currentMenu) {
            continentIndex = c;
            break;
        }
    }
    
    if (continentIndex < 0) {
        DEBUG_PRINTLN("Could not determine continent from menu context");
        return;
    }
    
    const char* continentName = timezones::getContinentName(continentIndex);
    int tzCount = timezones::getTimezoneCount(continentName);
    
    // The last item is "Retour", so if we selected it, don't do anything
    if (selectedIndex >= tzCount) {
        return;
    }
    
    // Show confirmation dialog
    if (!_ctx || !_ctx->screens || !_confirmTimezoneController) {
        return;
    }
    
    const timezones::Timezone* tz = timezones::getTimezone(continentName, selectedIndex);
    if (!tz) {
        DEBUG_PRINTLN("Could not get timezone");
        return;
    }
    
    _confirmTimezoneController->setTimezoneInfo(continentName, tz->name, tz->posixString);
    navigateTo(_confirmTimezoneController);
}
