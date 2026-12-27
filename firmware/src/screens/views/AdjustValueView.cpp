#include "AdjustValueView.h"

bool AdjustValueView::drawValue(int value, uint8_t valueY) {
    if (value == _lastValueDrawn) {
        return false; // No change, skip redraw
    }
    _lastValueDrawn = value;
    _display->setFont(u8g2_font_ncenB18_tf);
    // Room for a signed int, the UTF-8 degree sign and the terminator.
    char buffer[16] = {'\0'};
    const int writtenChars = snprintf(buffer, sizeof(buffer), "%d\xC2\xB0", value);
    if (writtenChars < 0 || writtenChars >= static_cast<int>(sizeof(buffer))) {
        return false;
    }
    const uint8_t valueWidth = _display->getUTF8Width(buffer);
    const uint8_t valueX = (_display->getDisplayWidth() - valueWidth) / 2;
    _display->setDrawColor(0);
    const uint8_t ascent = _display->getAscent();
    _display->drawBox(0, valueY - ascent, _display->getDisplayWidth(), ascent);
    _display->setDrawColor(1);
    _display->drawUTF8(valueX, valueY, buffer);
    return true;
}

void AdjustValueView::drawButtons() {
    const char* buttons[] = {"OK"};
    _display->drawButtons(buttons, 1, 0);
}

uint8_t AdjustValueView::start(const char* title, const int value) {
    reset();
    _display->clear();
    const uint8_t valueY = _display->drawTitle(title);
    drawValue(value, valueY);
    drawButtons();
    _display->sendBuffer();
    return valueY;
}

void AdjustValueView::reset() {
    _lastValueDrawn = INT32_MIN;
}
