#include "SleepService.h"
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "DebugUtils.h"
#include "../IDisplayManager.h"
#include "../ITemperatureController.h"

namespace services {

namespace {

void holdOutputLow(const gpio_num_t pin) {
    // Drive the pin to a defined inactive state and hold it during deep sleep.
    if (pin == GPIO_NUM_NC) {
        return;
    }
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
    gpio_pullup_dis(pin);
    gpio_pulldown_dis(pin);
    gpio_hold_en(pin);
}

} // namespace

void enterDeepSleep(AppContext* ctx) {
    if (ctx) {
        if (ctx->tempController) {
            ctx->tempController->setMode(ITemperatureController::OFF);
            DEBUG_PRINTLN("SleepService: temperature controller set to OFF");
        }
        if (ctx->display) {
            ctx->display->clearBuffer();
            ctx->display->sendBuffer();
        }

        holdOutputLow(ctx->proofingLedPin);
        holdOutputLow(ctx->coolingLedPin);
        holdOutputLow(ctx->heaterRelayPin);
        holdOutputLow(ctx->coolerRelayPin);
    }

    // The encoder button is active low. Keep its pull-up enabled so the pin
    // stays high until the button is pressed.
    const gpio_num_t buttonPin = ctx ? ctx->encoderButtonPin : GPIO_NUM_5;
    if (buttonPin != GPIO_NUM_NC) {
        gpio_pullup_en(buttonPin);
        const esp_err_t err =
            esp_deep_sleep_enable_gpio_wakeup(1ULL << buttonPin, ESP_GPIO_WAKEUP_GPIO_LOW);
        if (err != ESP_OK) {
            DEBUG_PRINT("SleepService: failed to enable GPIO wakeup: ");
            DEBUG_PRINTLN(err);
        }
    }

    // Keep held output levels during deep sleep to avoid floating pins.
    gpio_deep_sleep_hold_en();

    DEBUG_PRINTLN("SleepService: entering deep sleep. Press the encoder button to wake.");
    vTaskDelay(pdMS_TO_TICKS(500)); // Allow time for serial output and button release
    esp_deep_sleep_start();
}

} // namespace services
