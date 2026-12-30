#include "InputManager.h"
#include "DebugUtils.h"
#include <esp_timer.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

InputManager::InputManager(const gpio_num_t clkPin, gpio_num_t dtPin, gpio_num_t swPin) :
        // The EC11E has four quadrature transitions per detent, with both
        // switches open at rest (state 3). FOUR3 counts one step per detent.
        _encoder(clkPin, dtPin, RotaryEncoder::LatchMode::FOUR3),
        _encoderSWPin(swPin),
        _encoderClk(clkPin), _encoderDt(dtPin),
        _buttonIrq(false), _lastRawButtonReading(1), _buttonState(1),
        _initialized(false), _lastDebounceTime(0), _lastEncoderPosition(0),
        _pendingSteps(0), _buttonPressed(false)
{
    _encoder.setPosition(0);
}


void InputManager::resetEncoderPosition() {
    _encoder.setPosition(0);
    _lastEncoderPosition = 0;
    _pendingSteps = 0;
}

void InputManager::begin() {
    if (!_initialized) {
        initialiseInputHardware();
        _initialized = true;
        _encoder.tick();
        resetEncoderPosition();

        // Poll at a fixed 2 ms period so menu animation and display writes do
        // not delay quadrature sampling. Priority 2 is above the Arduino loop
        // task, but the task only reads two GPIOs and runs briefly.
        if (xTaskCreate(encoderTask, "encoder", 2048, this, 2, nullptr) != pdPASS) {
            DEBUG_PRINTLN("Failed to create encoder task");
        }
        return;
    }
    _encoder.tick();
    resetEncoderPosition();
}

void InputManager::encoderTask(void* arg) {
    auto* self = static_cast<InputManager*>(arg);
    const TickType_t period = pdMS_TO_TICKS(2);
    TickType_t lastWake = xTaskGetTickCount();
    for (;;) {
        self->_encoder.tick();
        vTaskDelayUntil(&lastWake, period);
    }
}

void InputManager::initialiseInputHardware()
{
    // Encoder channels are polled; only the push button uses an interrupt.
    gpio_config_t encoderCfg = {
        .pin_bit_mask = (1ULL << _encoderClk) | (1ULL << _encoderDt),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&encoderCfg);

    gpio_config_t buttonCfg = {
        .pin_bit_mask = (1ULL << _encoderSWPin),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE
    };
    gpio_config(&buttonCfg);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(_encoderSWPin, InputManager::isrButton, this);
}

void InputManager::update() {
    // The encoder is sampled by encoderTask(); only read the accumulated
    // position here so menu animation cannot cause missed steps.
    const long pos = _encoder.getPosition();
    const long delta = pos - _lastEncoderPosition;
    if (delta != 0) {
        // Negate the library position: on this board it counts down when the
        // knob is turned clockwise. Keep positive pending steps for CW.
        _pendingSteps -= (int)delta;
        _lastEncoderPosition = pos;
    }

    // Handle button press with ISR edge gating and debounce
    if (_buttonIrq) {
        _buttonIrq = false;
        _lastDebounceTime = (unsigned long)(esp_timer_get_time() / 1000ULL);
    }
    if (((unsigned long)(esp_timer_get_time() / 1000ULL) - _lastDebounceTime) > _debounceDelay) {
        if (_lastRawButtonReading != _buttonState) {
            _buttonState = _lastRawButtonReading;
            if (_buttonState == 0) {
                _buttonPressed = true;
            }
        }
    }
}

IInputManager::EncoderDirection InputManager::getEncoderDirection() {
    if (_pendingSteps > 0) {
        _pendingSteps--;
        return IInputManager::EncoderDirection::Clockwise;
    }
    if (_pendingSteps < 0) {
        _pendingSteps++;
        return IInputManager::EncoderDirection::CounterClockwise;
    }
    return IInputManager::EncoderDirection::None;
}

int InputManager::getPendingSteps() const {
    return _pendingSteps >= 0 ? _pendingSteps : -_pendingSteps;
}

void IRAM_ATTR InputManager::isrButton(void* arg) {
    auto* self = static_cast<InputManager*>(arg);
    self->_lastRawButtonReading = gpio_get_level(self->_encoderSWPin);
    self->_buttonIrq = true;
}

bool InputManager::isButtonPressed() {
    if (_buttonPressed) {
        _buttonPressed = false; // Clear the flag
        return true;
    }
    return false;
}
