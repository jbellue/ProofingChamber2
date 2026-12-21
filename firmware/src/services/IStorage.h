#pragma once
#include <Arduino.h>

namespace services {
    struct IStorage {
        virtual ~IStorage() {}
        virtual bool begin() = 0;
        virtual int getInt(const char* key, const int defaultValue = 0) = 0;
        virtual float getFloat(const char* key, const float defaultValue = 0.0f) = 0;
        virtual bool getCharArray(const char* key, char* buffer, const size_t bufferSize, const char* defaultValue = "") = 0;
        virtual bool setInt(const char* key, const int value) = 0;
        virtual bool setFloat(const char* key, const float value) = 0;
        virtual bool setCharArray(const char* key, const char* value) = 0;
    };
}
