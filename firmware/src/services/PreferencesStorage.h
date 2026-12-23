#pragma once

#include "IStorage.h"
#include <Preferences.h>

namespace services {

class PreferencesStorage : public IStorage {
public:
    bool begin() override;
    int getInt(const char* key, int defaultValue = 0) override;
    float getFloat(const char* key, float defaultValue = 0.0f) override;
    bool getCharArray(const char* key, char* buffer, size_t bufferSize,
                      const char* defaultValue = "") override;
    bool setInt(const char* key, int value) override;
    bool setFloat(const char* key, float value) override;
    bool setCharArray(const char* key, const char* value) override;

private:
    void initKeyIfMissing(const char* key, int defaultValue);
    void initKeyIfMissing(const char* key, const char* defaultValue);

    Preferences _preferences;
    bool _initialized = false;
};

}  // namespace services
