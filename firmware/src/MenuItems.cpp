#include "MenuItems.h"
#include "Timezones.h"
#include "TimezoneHelpers.h"
#include "AppContext.h"
#include "services/IStorage.h"
#include "StorageConstants.h"
#include <cstring>

// Define the exported pointer for the generated timezone menu
Menu::MenuItem* timezoneMenu = nullptr;

// Dynamic timezone menu generation
namespace {
    constexpr int MAX_CONTINENTS = 32;

    // Static storage: no heap allocation and no fragmentation at boot.
    static Menu::MenuItem* timezoneSubmenus[MAX_CONTINENTS] = {};
    static Menu::MenuItem timezoneMenuAllocated[MAX_CONTINENTS + 2] = {};
    static Menu::MenuItem timezoneItems[timezones::TIMEZONE_COUNT + 2 * MAX_CONTINENTS] = {};
    static bool timezoneMenusInitialized = false;

    constexpr Menu::MenuItem makeBackItem(Menu::MenuItem* target) {
        return {"Retour", iconBack, target, nullptr};
    }

    // Position of "Fuseau horaire" inside moreSettingsMenu.
    constexpr uint8_t TIMEZONE_MENU_ITEM_INDEX = 2;
    
    // Helper function to find the current timezone based on saved location/POSIX.
    // Returns the global timezone index.
    int findCurrentTimezone(const char* posixString, const char* nameString) {
        if (nameString && nameString[0] != '\0') {
            const char* slash = strchr(nameString, '/');
            if (slash && slash != nameString) {
                const size_t continentLength = static_cast<size_t>(slash - nameString);
                if (continentLength < 32) {
                    char continent[32];
                    memcpy(continent, nameString, continentLength);
                    continent[continentLength] = '\0';
                    const int byName = timezones::findTimezoneIndexByName(continent, slash + 1);
                    if (byName >= 0) {
                        return byName;
                    }
                }
            }
        }
        if (!posixString || posixString[0] == '\0') {
            // Return default timezone (Paris) if no timezone is saved
            return timezones::DEFAULT_TIMEZONE_INDEX;
        }
        
        // Use the helper function from Timezones.h
        return timezones::findTimezoneIndex(posixString);
    }
    
    // Helper to get continent index for a timezone
    int getContinentIndexForTimezone(int timezoneIndex) {
        if (timezoneIndex < 0 || timezoneIndex >= timezones::TIMEZONE_COUNT) {
            return 0;
        }
        
        const char* tzContinent = timezones::TIMEZONES[timezoneIndex].continent;
        int continentCount = timezones::getContinentCount();
        
        for (int c = 0; c < continentCount; c++) {
            const char* continentName = timezones::getContinentName(c);
            if (strcmp(continentName, tzContinent) == 0) {
                return c;
            }
        }
        return 0;
    }
    
    // Helper to get local timezone index within a continent
    int getLocalTimezoneIndex(int globalTimezoneIndex) {
        if (globalTimezoneIndex < 0 || globalTimezoneIndex >= timezones::TIMEZONE_COUNT) {
            return 0;
        }
        
        const char* targetContinent = timezones::TIMEZONES[globalTimezoneIndex].continent;
        int localIndex = 0;
        
        for (int i = 0; i < globalTimezoneIndex; i++) {
            if (strcmp(timezones::TIMEZONES[i].continent, targetContinent) == 0) {
                localIndex++;
            }
        }
        return localIndex;
    }

    void initializeTimezoneMenus(AppContext* ctx) {
        if (timezoneMenusInitialized) return;
        
        // Try to read current timezone from storage
        char currentTimezone[64] = "";
        char currentTimezoneName[64] = "";
        if (ctx && ctx->storage) {
            ctx->storage->getCharArray(storage::keys::TIMEZONE_KEY, currentTimezone, sizeof(currentTimezone), "");
            ctx->storage->getCharArray(storage::keys::TIMEZONE_NAME_KEY, currentTimezoneName, sizeof(currentTimezoneName), "");
        }
        
        // Find which timezone is currently selected
        const int currentTimezoneIndex = findCurrentTimezone(currentTimezone, currentTimezoneName);
        const int currentContinentIndex = getContinentIndexForTimezone(currentTimezoneIndex);
        const int currentLocalIndex = getLocalTimezoneIndex(currentTimezoneIndex);

        // Get continent count
        const int continentCount = timezones::getContinentCount();
        if (continentCount > MAX_CONTINENTS) {
            return;
        }

        // Populate the top-level timezone (continent) menu.
        for (int c = 0; c < continentCount; c++) {
            const char* continentName = timezones::getContinentName(c);
            timezoneMenuAllocated[c].name = continentName;
            // Show icon in front of currently selected continent
            timezoneMenuAllocated[c].icon = (c == currentContinentIndex) ? iconCheck : nullptr;
            timezoneMenuAllocated[c].subMenu = nullptr; // set after submenus are created
            timezoneMenuAllocated[c].action = nullptr;
        }
        timezoneMenuAllocated[continentCount] = makeBackItem(moreSettingsMenu);
        timezoneMenuAllocated[continentCount + 1] = {nullptr, nullptr, nullptr, nullptr};

        // Build submenus from one flat static pool.
        Menu::MenuItem* cursor = timezoneItems;
        for (int c = 0; c < continentCount; c++) {
            const char* continentName = timezones::getContinentName(c);
            const int tzCount = timezones::getTimezoneCount(continentName);
            timezoneSubmenus[c] = cursor;
            
            // Populate menu items from timezone data
            for (int i = 0; i < tzCount; i++) {
                const timezones::Timezone* tz = timezones::getTimezone(continentName, i);
                if (!tz) continue;
                
                // Check if this is the currently selected timezone
                bool isCurrent = (c == currentContinentIndex && i == currentLocalIndex);
                cursor[i].name = tz->name;
                cursor[i].icon = isCurrent ? iconCheck : nullptr;
                cursor[i].subMenu = nullptr;
                // All timezone items use the same generic handler that uses timezone data
                cursor[i].action = &MenuActions::selectTimezoneByData;
            }
            
            // Add "Retour" and the null terminator
            cursor[tzCount] = makeBackItem(timezoneMenuAllocated);
            cursor[tzCount + 1] = {nullptr, nullptr, nullptr, nullptr};
            cursor += tzCount + 2;
        }

        timezoneMenusInitialized = true;
    }
}

// Call this from MenuItems initialization
void initializeAllMenus(AppContext* ctx) {
    initializeTimezoneMenus(ctx);
    
    const int continentCount = timezones::getContinentCount();
    if (continentCount > MAX_CONTINENTS) {
        return;
    }
    
    // Set up timezone submenu pointers after initialization
    for (int c = 0; c < continentCount; c++) {
        timezoneMenuAllocated[c].subMenu = timezoneSubmenus[c];
    }

    // Expose the allocated menu via the extern pointer
    timezoneMenu = timezoneMenuAllocated;

    // Ensure the "Fuseau horaire" item points to the initialized timezone menu
    moreSettingsMenu[TIMEZONE_MENU_ITEM_INDEX].subMenu = timezoneMenu;
}

// Update the check icons to match current saved timezone selection
void refreshTimezoneSelectionIcons(AppContext* ctx) {
    // Ensure menus exist and are fully wired
    if (!timezoneMenusInitialized) {
        initializeAllMenus(ctx);
    }
    // Read current timezone
    char currentTimezone[64] = "";
    char currentTimezoneName[64] = "";
    if (ctx && ctx->storage) {
        ctx->storage->getCharArray(storage::keys::TIMEZONE_KEY, currentTimezone, sizeof(currentTimezone), "");
        ctx->storage->getCharArray(storage::keys::TIMEZONE_NAME_KEY, currentTimezoneName, sizeof(currentTimezoneName), "");
    }
    // Find indices
    const int currentTimezoneIndex = findCurrentTimezone(currentTimezone, currentTimezoneName);
    const int currentContinentIndex = getContinentIndexForTimezone(currentTimezoneIndex);
    const int currentLocalIndex = getLocalTimezoneIndex(currentTimezoneIndex);
    
    const int continentCount = timezones::getContinentCount();
    if (continentCount > MAX_CONTINENTS) {
        return;
    }

    // Update continent icons
    for (int c = 0; c < continentCount; c++) {
        timezoneMenuAllocated[c].icon = (c == currentContinentIndex) ? iconCheck : nullptr;
        // Update timezone icons per continent
        const char* continentName = timezones::getContinentName(c);
        const int tzCount = timezones::getTimezoneCount(continentName);
        for (int i = 0; i < tzCount; i++) {
            timezoneSubmenus[c][i].icon = (c == currentContinentIndex && i == currentLocalIndex) ? iconCheck : nullptr;
        }
    }
}

Menu::MenuItem mainMenu[] = {
    {"Pousse imm\xC3\xA9" "diate",       iconProof,    nullptr,          &MenuActions::proofNowAction},
    {"Pousse diff\xC3\xA9r\xC3\xA9" "e", iconCool,     delayedProofMenu, nullptr},
    {"R\xC3\xA9glages",                  iconSettings, settingsMenu,     nullptr},
    {"\xC3\x89teindre",                  iconReset,    nullptr,          &MenuActions::powerOff},
    {nullptr,                            nullptr,      nullptr,          nullptr} // End of menu
};

Menu::MenuItem delayedProofMenu[] = {
    {"Pousser \xC3\xA0...", iconClock,     nullptr,  &MenuActions::proofAtAction},
    {"Pousser dans...",     iconHourglass, nullptr,  &MenuActions::proofInAction},
    makeBackItem(mainMenu),
    {nullptr,               nullptr,       nullptr,  nullptr} // End of menu
};

Menu::MenuItem settingsMenu[] = {
    {"Chaud",          iconHotSettings,  hotMenu,          nullptr},
    {"Froid",          iconColdSettings, coldMenu,         nullptr},
    {"Avanc\xC3\xA9s", iconSettings,     moreSettingsMenu, nullptr},
    makeBackItem(mainMenu),
    {nullptr,          nullptr,          nullptr,          nullptr} // End of menu
};

Menu::MenuItem moreSettingsMenu[] = {
    {"Donn\xC3\xA9" "es", iconCool,  nullptr,       &MenuActions::showDataDisplay},
    {"Reset du WiFi",     iconWiFi,  nullptr,       &MenuActions::resetWiFiAndReboot},
    {"Fuseau horaire",    iconClock, timezoneMenu,  nullptr},
    {"Red\xC3\xA9marrer", iconReset, nullptr,       &MenuActions::reboot},
    makeBackItem(settingsMenu),
    {nullptr,             nullptr,   nullptr,       nullptr} // End of menu
};

Menu::MenuItem hotMenu[] = {
    {"Limite basse",                       iconColdSettings, nullptr,      &MenuActions::adjustHotLowerLimit},
    {"Limite haute",                       iconHotSettings,  nullptr,      &MenuActions::adjustHotHigherLimit},
    makeBackItem(settingsMenu),
    {nullptr,                              nullptr,          nullptr,      nullptr} // End of menu
};

Menu::MenuItem coldMenu[] = {
    {"Limite basse",                       iconColdSettings, nullptr,      &MenuActions::adjustColdLowerLimit},
    {"Limite haute",                       iconHotSettings,  nullptr,      &MenuActions::adjustColdHigherLimit},
    makeBackItem(settingsMenu),
    {nullptr,                              nullptr,          nullptr,      nullptr} // End of menu
};


