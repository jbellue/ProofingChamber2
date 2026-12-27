#include "ConfirmTimezoneView.h"

void ConfirmTimezoneView::setTimezone(const char* continentName, const char* timezoneName) {
    _continentName = continentName;
    _timezoneName = timezoneName;
}

void ConfirmTimezoneView::start() {
    _display->clear();
    if (_timezoneName) {
        char buffer[50];
        snprintf(buffer, sizeof(buffer), "Enregistrer le fuseau\n%s\n%s ?", _continentName, _timezoneName);
        _display->drawTitle(buffer, 20);
    } else {
        _display->drawTitle("Enregistrer le fuseau ?", 20);
    }
    drawButtons(true);
}

void ConfirmTimezoneView::drawButtons(bool onCancelSelected) {
    const char* buttons[] = {"OK", "Annuler"};
    _display->drawButtons(buttons, 2, onCancelSelected ? 1 : 0);
}
