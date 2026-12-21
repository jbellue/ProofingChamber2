#include "WiFiResetView.h"
#include "../../icons.h"


void WiFiResetView::start() {
    _display->clear();
    _display->drawTitle("Effacer tous les\nparam\xC3\xA8tres du WiFi ?", 20);
    drawButtons(true);
    _display->sendBuffer();
}

void WiFiResetView::drawButtons(bool onCancelSelected) {
    const char* buttons[] = {"Confirmer", "Annuler"};
    _display->drawButtons(buttons, 2, onCancelSelected ? 1 : 0);
}

void WiFiResetView::showResetMessage() {
    _display->clear();
    _display->setFont(u8g2_font_t0_11_tf);
    const uint8_t titleHeight = _display->getDisplayHeight() / 2 - _display->getAscent();
    _display->drawTitle("Reset du Wi-Fi\n" "et red\xC3\xA9marrage...", titleHeight);
    _display->sendBuffer();
}
