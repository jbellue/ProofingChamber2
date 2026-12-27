#include "PowerOffView.h"

void PowerOffView::start() {
    _display->clear();
    _display->drawTitle("\xC3\x89teindre ?", 20);
    drawButtons(true);
}

void PowerOffView::drawButtons(bool onCancelSelected) {
    const char* buttons[] = {"Confirmer", "Annuler"};
    _display->drawButtons(buttons, 2, onCancelSelected ? 1 : 0);
}
