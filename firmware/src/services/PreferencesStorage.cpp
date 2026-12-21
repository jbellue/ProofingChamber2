#include "PreferencesStorage.h"
#include "../DebugUtils.h"
#include "../StorageConstants.h"

#include <cstring>

namespace services {

bool PreferencesStorage::begin() {
    if (_initialized) {
        return true;
    }

    if (!_preferences.begin("Proofi", false)) {
        DEBUG_PRINTLN("Failed to initialize Preferences");
        return false;
    }

    initKeyIfMissing(storage::keys::HOT_LOWER_LIMIT_KEY,
                     storage::defaults::HOT_LOWER_LIMIT_DEFAULT);
    initKeyIfMissing(storage::keys::HOT_UPPER_LIMIT_KEY,
                     storage::defaults::HOT_UPPER_LIMIT_DEFAULT);
    initKeyIfMissing(storage::keys::COLD_LOWER_LIMIT_KEY,
                     storage::defaults::COLD_LOWER_LIMIT_DEFAULT);
    initKeyIfMissing(storage::keys::COLD_UPPER_LIMIT_KEY,
                     storage::defaults::COLD_UPPER_LIMIT_DEFAULT);
    initKeyIfMissing(storage::keys::TIMEZONE_KEY, storage::defaults::TIMEZONE_DEFAULT);
    initKeyIfMissing(storage::keys::TIMEZONE_NAME_KEY, storage::defaults::TIMEZONE_NAME_DEFAULT);

    DEBUG_PRINTLN("Preferences initialized successfully");
    _initialized = true;
    return true;
}

int PreferencesStorage::getInt(const char* key, const int defaultValue) {
    if (!_initialized) {
        DEBUG_PRINTLN("Storage not initialized");
        return defaultValue;
    }
    return _preferences.getInt(key, defaultValue);
}

float PreferencesStorage::getFloat(const char* key, const float defaultValue) {
    if (!_initialized) {
        DEBUG_PRINTLN("Storage not initialized");
        return defaultValue;
    }
    return _preferences.getFloat(key, defaultValue);
}

bool PreferencesStorage::getCharArray(const char* key, char* buffer, const size_t bufferSize,
                                      const char* defaultValue) {
    if (!buffer || bufferSize == 0) {
        return false;
    }
    if (!_initialized) {
        DEBUG_PRINTLN("Storage not initialized");
        strncpy(buffer, defaultValue, bufferSize - 1);
        buffer[bufferSize - 1] = '\0';
        return false;
    }

    const bool keyExists = _preferences.isKey(key);
    if (keyExists) {
        _preferences.getString(key, buffer, bufferSize);
    } else {
        DEBUG_PRINTLN("Key not found, using default value");
        strncpy(buffer, defaultValue, bufferSize - 1);
        buffer[bufferSize - 1] = '\0';
    }
    return keyExists;
}

bool PreferencesStorage::setInt(const char* key, const int value) {
    if (!_initialized) {
        DEBUG_PRINTLN("Storage not initialized");
        return false;
    }
    return _preferences.putInt(key, value) > 0;
}

bool PreferencesStorage::setFloat(const char* key, const float value) {
    if (!_initialized) {
        DEBUG_PRINTLN("Storage not initialized");
        return false;
    }
    return _preferences.putFloat(key, value) > 0;
}

bool PreferencesStorage::setCharArray(const char* key, const char* value) {
    if (!_initialized) {
        DEBUG_PRINTLN("Storage not initialized");
        return false;
    }
    return _preferences.putString(key, value) > 0;
}

void PreferencesStorage::initKeyIfMissing(const char* key, const int defaultValue) {
    if (!_preferences.isKey(key)) {
        _preferences.putInt(key, defaultValue);
    }
}

void PreferencesStorage::initKeyIfMissing(const char* key, const char* defaultValue) {
    if (!_preferences.isKey(key)) {
        _preferences.putString(key, defaultValue);
    }
}

}  // namespace services
