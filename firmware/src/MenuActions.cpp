#include "SimpleTime.h"
#include "MenuActions.h"
#include "MenuItems.h"
#include "DebugUtils.h"
#include "screens/controllers/AdjustTimeController.h"
#include "screens/Menu.h"
#include "Timezones.h"
#include "TimezoneHelpers.h"
#include "StorageConstants.h"

// Static member definitions
SimpleTime MenuActions::s_proofInTime(0, 0, 0);
SimpleTime MenuActions::s_proofAtTime(0, 0, 0);

MenuActions::MenuActions(AppContext* ctx, AdjustValueController* adjustValueController, 
        AdjustTimeController* adjustTimeController, ProofingController* proofingController, CoolingController* coolingController,
        WiFiResetController* wifiResetController, RebootController* rebootController, DataDisplayController* dataDisplayController, ConfirmTimezoneController* confirmTimezoneController, PowerOffController* powerOffController) :
    _ctx(ctx),
    _adjustTimeController(adjustTimeController),
    _adjustValueController(adjustValueController),
    _proofingController(proofingController),
    _coolingController(coolingController),
    _wifiResetController(wifiResetController),
    _rebootController(rebootController),
    _powerOffController(powerOffController),
    _dataDisplayController(dataDisplayController),
    _confirmTimezoneController(confirmTimezoneController)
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

void MenuActions::prepareValueAdjust(const char* title, const char* key) {
    if (!_adjustValueController) {
        return;
    }
    _adjustValueController->prepare(title, key);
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
    if (getLocalTime(&timeinfo)) {
        startTime.hours = timeinfo.tm_hour;
        startTime.minutes = timeinfo.tm_min;
    } else {
        DEBUG_PRINTLN("Failed to obtain time, defaulting to 0:00");
    }
    
    _coolingController->prepare(&calculateProofAtEndTime, _proofingController, menu);
    _adjustTimeController->prepare("Pousser \xC3\xA0...", _coolingController, menu, startTime, TimeMode::ProofAt);
}

void MenuActions::adjustHotLowerLimit() {
    prepareValueAdjust("Limite basse\n" "de chauffe", storage::keys::HOT_LOWER_LIMIT_KEY);
}

void MenuActions::adjustHotHigherLimit() {
    prepareValueAdjust("Limite haute\n" "de chauffe", storage::keys::HOT_UPPER_LIMIT_KEY);
}

void MenuActions::adjustColdLowerLimit() {
    prepareValueAdjust("Limite basse\n" "de froid", storage::keys::COLD_LOWER_LIMIT_KEY);
}

void MenuActions::adjustColdHigherLimit() {
    prepareValueAdjust("Limite haute\n" "de froid", storage::keys::COLD_UPPER_LIMIT_KEY);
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
    struct tm now;
    getLocalTime(&now);
    time_t nowTime = mktime(&now);
    time_t delayInSeconds =
        s_proofInTime.days * 86400 +
        s_proofInTime.hours * 3600 +
        s_proofInTime.minutes * 60;
    return nowTime + delayInSeconds;
}

time_t MenuActions::calculateProofAtEndTime() {
    // Convert stored time to target time_t
    struct tm targetTime;
    getLocalTime(&targetTime);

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
