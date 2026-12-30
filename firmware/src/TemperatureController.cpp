#include "TemperatureController.h"
#include "DebugUtils.h"
#include "services/IStorage.h"
#include "StorageConstants.h"
#include "TemperatureLimits.h"

TemperatureController::TemperatureController(const gpio_num_t heaterPin, const gpio_num_t coolerPin, const gpio_num_t proofingLedPin, const gpio_num_t coolingLedPin)
    : _heaterPin(heaterPin)
    , _coolerPin(coolerPin)
    , _proofingLedPin(proofingLedPin)
    , _coolingLedPin(coolingLedPin)
    , _currentMode(OFF)
    , _storage(nullptr)
    , _lowerLimit(0)
    , _higherLimit(0)
    , _isHeating(false)
    , _isCooling(false)
{
}

void TemperatureController::setStorage(services::IStorage* storage) {
    _storage = storage;
}

void TemperatureController::begin() {
    turnHeater(false);
    turnCooler(false);
}

void TemperatureController::setMode(Mode mode) {
    if (_currentMode == mode) return;
    
    _currentMode = mode;
    loadTemperatureSettings();

    // Safety: turn off both relays when changing modes
    turnHeater(false);
    turnCooler(false);

    // Control LEDs based on mode
    switch (_currentMode) {
        case HEATING:
            gpio_set_level(_proofingLedPin, 1);
            gpio_set_level(_coolingLedPin, 0);
            break;
        case COOLING:
            gpio_set_level(_proofingLedPin, 0);
            gpio_set_level(_coolingLedPin, 1);
            break;
        case OFF:
            gpio_set_level(_proofingLedPin, 0);
            gpio_set_level(_coolingLedPin, 0);
            break;
    }
}

void TemperatureController::loadTemperatureSettings() {
    if (_currentMode == OFF) {
        return;
    }

    if (!_storage) {
        DEBUG_PRINTLN("Storage unavailable - using built-in defaults");
        if (_currentMode == HEATING) {
            _lowerLimit = storage::defaults::HOT_LOWER_LIMIT_DEFAULT;
            _higherLimit = storage::defaults::HOT_UPPER_LIMIT_DEFAULT;
        } else {
            _lowerLimit = storage::defaults::COLD_LOWER_LIMIT_DEFAULT;
            _higherLimit = storage::defaults::COLD_UPPER_LIMIT_DEFAULT;
        }
    } else if (_currentMode == HEATING) {
        _lowerLimit = _storage->getInt(storage::keys::HOT_LOWER_LIMIT_KEY, storage::defaults::HOT_LOWER_LIMIT_DEFAULT);
        _higherLimit = _storage->getInt(storage::keys::HOT_UPPER_LIMIT_KEY, storage::defaults::HOT_UPPER_LIMIT_DEFAULT);
    } else {
        _lowerLimit = _storage->getInt(storage::keys::COLD_LOWER_LIMIT_KEY, storage::defaults::COLD_LOWER_LIMIT_DEFAULT);
        _higherLimit = _storage->getInt(storage::keys::COLD_UPPER_LIMIT_KEY, storage::defaults::COLD_UPPER_LIMIT_DEFAULT);
    }

    if (!temperature::isValidLimitPair(_lowerLimit, _higherLimit)) {
        DEBUG_PRINTLN("Stored temperature limits are invalid - using defaults");
        if (_currentMode == HEATING) {
            _lowerLimit = storage::defaults::HOT_LOWER_LIMIT_DEFAULT;
            _higherLimit = storage::defaults::HOT_UPPER_LIMIT_DEFAULT;
        } else {
            _lowerLimit = storage::defaults::COLD_LOWER_LIMIT_DEFAULT;
            _higherLimit = storage::defaults::COLD_UPPER_LIMIT_DEFAULT;
        }
    }

    DEBUG_PRINT("Mode: ");
    DEBUG_PRINTLN(_currentMode == HEATING ? "HEATING" : "COOLING");
    DEBUG_PRINT("Lower: ");
    DEBUG_PRINTLN(_lowerLimit);
    DEBUG_PRINT("Higher: ");
    DEBUG_PRINTLN(_higherLimit);
}

void TemperatureController::reloadSettings() {
    loadTemperatureSettings();
}

void TemperatureController::update(float currentTemp) {
    if (_currentMode == OFF) {
        turnHeater(false);
        turnCooler(false);
        return;
    }

    updateRelays(currentTemp);
}

/**
 * @brief Updates the heating/cooling relays based on current temperature and mode.
 * 
 * This method implements hysteresis control using lower and higher temperature limits.
 * The hysteresis prevents rapid relay switching by creating a temperature range:
 * - In HEATING mode: heater turns ON below lower limit, OFF above higher limit
 * - In COOLING mode: cooler turns ON above higher limit, OFF below lower limit
 * 
 * The gap between lower and higher limits provides the hysteresis band that
 * maintains temperature stability and protects relay lifespan.
 * 
 * @param currentTemp The current temperature reading to compare against limits
 */
void TemperatureController::updateRelays(float currentTemp) {
    switch (_currentMode) {
        case HEATING:
            if (currentTemp < _lowerLimit) {
                turnHeater(true);
                turnCooler(false);
            } else if (currentTemp > _higherLimit) {
                turnHeater(false);
                turnCooler(false);
            }
            break;
        case COOLING:
            if (currentTemp > _higherLimit) {
                turnCooler(true);
                turnHeater(false);
            } else if (currentTemp < _lowerLimit) {
                turnCooler(false);
                turnHeater(false);
            }
            break;
        case OFF: // No action needed
            break;
    }
}

TemperatureController::Mode TemperatureController::getMode() const {
    return _currentMode;
}

bool TemperatureController::isHeating() const {
    return _isHeating;
}

bool TemperatureController::isCooling() const {
    return _isCooling;
}

void TemperatureController::turnHeater(bool on) {
    gpio_set_level(_heaterPin, on ? 1 : 0);
    if (_isHeating == on) {
        return;
    }
    _isHeating = on;
    DEBUG_PRINTLN(on ? "Turning the heater ON" : "Turning the heater OFF");
}

void TemperatureController::turnCooler(bool on) {
    gpio_set_level(_coolerPin, on ? 1 : 0);
    if (_isCooling == on) {
        return;
    }
    _isCooling = on;
    DEBUG_PRINTLN(on ? "Turning the cooler ON" : "Turning the cooler OFF");
}
