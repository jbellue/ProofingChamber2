#include "DataDisplayView.h"

void DataDisplayView::start() {
    reset();
    _display->clear();
    drawTitle();
    drawButtons();
}

void DataDisplayView::drawTitle() {
    const char* title = "Debug";
    _display->drawTitle(title);
}
void DataDisplayView::drawButtons() {
    const char* buttons[] = { "Retour" };
    _display->drawButtons(buttons, 1, 0);
}

void DataDisplayView::reset() {
    _lastTemperature = -273.15;
    _lastMinute = -1;
}

void DataDisplayView::drawTimeZone(const char* timezone) {
    _display->setFont(u8g2_font_t0_11_tf);
    const uint8_t screenWidth = _display->getDisplayWidth();
    const uint8_t tzY = 38;
    const uint8_t ascent = _display->getAscent();
    const uint8_t height = ascent - _display->getDescent();

    // Measure string width using UTF-8-aware width
    const uint8_t width = _display->getUTF8Width(timezone);

    // Clear the entire line area to avoid artifacts
    _display->setDrawColor(0);
    _display->drawBox(0, tzY - ascent, screenWidth, height);
    _display->setDrawColor(1);

    // Center if it fits; otherwise left-align at 0
    uint8_t tzX = (width < screenWidth) ? (uint8_t)((screenWidth - width) / 2) : 0;
    _display->drawUTF8(tzX, tzY, timezone);
}

bool DataDisplayView::drawTemperature(float temperatureC) {
    if (abs(_lastTemperature - temperatureC) < 0.1) {
        return false; // No significant change, skip redraw
    }
    _lastTemperature = temperatureC;
    drawTemperatureValue(temperatureC, 49, TextAlign::Center, "°C", "99.9°C");
    return true;
}

bool DataDisplayView::drawTime(const tm &now) {
    if (_lastMinute == now.tm_min) {
        return false; // No change within the same minute
    }
    char timeBuffer[15] = {0}; // "HH:MM DD/MM/YY"
    snprintf(timeBuffer, sizeof(timeBuffer), "%02d:%02d %02d/%02d/%02d",
             now.tm_hour, now.tm_min,
             now.tm_mday, now.tm_mon + 1, now.tm_year % 100);

    _display->setFont(u8g2_font_t0_11_tf);
    const uint8_t timeWidth = _display->getUTF8Width(timeBuffer);
    const uint8_t timeHeight = _display->getAscent() - _display->getDescent();
    const uint8_t timeX = (_display->getDisplayWidth() - timeWidth) / 2;
    const uint8_t timeY = 23;

    _display->setDrawColor(0);
    _display->drawBox(timeX, timeY - _display->getAscent(), timeWidth, timeHeight);
    _display->setDrawColor(1);

    _display->drawUTF8(timeX, timeY, timeBuffer);
    _lastMinute = now.tm_min;
    return true;
}
