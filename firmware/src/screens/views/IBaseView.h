#pragma once

#include "../../IDisplayManager.h"
#include <U8g2lib.h>
#include <cstdio>

class IBaseView {
public:
    enum class TextAlign { Left, Center, Right };

    explicit IBaseView(IDisplayManager* display) : _display(display) {}
    virtual ~IBaseView() = default;

protected:
    // Draw a formatted temperature at the given baseline and clear the same
    // area using the widest expected value in clearTemplate.
    void drawTemperatureValue(const float temperature, const uint8_t y,
                              const TextAlign align, const char* suffix,
                              const char* clearTemplate) {
        if (!_display) return;

        _display->setFont(u8g2_font_t0_11_tf);
        char buffer[16];
        snprintf(buffer, sizeof(buffer), "%.1f%s", temperature, suffix);

        const uint8_t width = _display->getUTF8Width(clearTemplate);
        uint8_t x = 0;
        if (align == TextAlign::Center) {
            x = (_display->getDisplayWidth() - width) / 2;
        } else if (align == TextAlign::Right) {
            x = _display->getDisplayWidth() - width;
        }
        const uint8_t height = _display->getAscent() - _display->getDescent();

        _display->setDrawColor(0);
        _display->drawBox(x, y - _display->getAscent(), width, height);
        _display->setDrawColor(1);
        _display->drawUTF8(x, y, buffer);
    }

    IDisplayManager* _display;
};
