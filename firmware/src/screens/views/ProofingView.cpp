#include "ProofingView.h"
#include "../../DebugUtils.h"
#include "../../icons.h"

void ProofingView::start(float currentTemp, Graph& graph) {
    reset();
    _display->clear();
    _display->drawTitle("En pousse depuis");
    const char* buttons[] = {"Annuler"};
    _display->drawButtons(buttons, 1, 0);
    drawTemperature(currentTemp);
    drawTime(0);
    drawGraph(graph);
}

bool ProofingView::drawTime(const time_t diffSeconds) {
    if (diffSeconds - _lastTimeDrawn < 60) {
        return false; // No change, skip redraw
    }
    _lastTimeDrawn = diffSeconds;
    const int total_minutes = diffSeconds / 60;
    const int hours = total_minutes / 60;
    const int minutes = total_minutes % 60;

    char timeBuffer[8] = {'\0'};
    if (hours > 0) {
        snprintf(timeBuffer, sizeof(timeBuffer), "%dh%02dm", hours, minutes);
    } else {
        snprintf(timeBuffer, sizeof(timeBuffer), "%dm", minutes);
    }
    _display->setFont(u8g2_font_ncenB18_tf);

    const uint8_t timeWidth = _display->getStrWidth(timeBuffer);
    const uint8_t timeX = (_display->getDisplayWidth() - timeWidth) / 2;
    const uint8_t timeY = 36;
    const uint8_t fontHeight = _display->getAscent() - _display->getDescent();

    _display->setDrawColor(0);
    _display->drawBox(timeX, timeY - _display->getAscent(), timeWidth, fontHeight);

    _display->setDrawColor(1);
    _display->drawUTF8(timeX, timeY, timeBuffer);
    return true;
}

bool ProofingView::drawTemperature(const float currentTemp) {
    if (abs(currentTemp - _lastTempDrawn) < 0.1) {
        return false; // No significant change, skip redraw
    }
    _lastTempDrawn = currentTemp;
    drawTemperatureValue(currentTemp, 44, TextAlign::Right, "°", "99.9°");
    return true;
}

bool ProofingView::drawIcons(OptionalBool iconState) {
    if (iconState == _lastIconState) {
        return false; // No change, skip redraw
    }
    _lastIconState = iconState;
    const uint8_t proofIconSize = 10;
    const uint8_t iconsX = 2;
    const uint8_t iconY = 23;

    if (iconState.getValue()) {
        _display->drawXBMP(iconsX, iconY, proofIconSize, proofIconSize, iconProof);
    } else {
        _display->setDrawColor(0);
        _display->drawBox(iconsX, iconY, proofIconSize, proofIconSize);
        _display->setDrawColor(1);
    }
    return true;
}


void ProofingView::drawGraph(Graph& graph) {
    _display->setDrawColor(1);
    graph.draw(_display, _display->getDisplayWidth() - 30, 48);
}

void ProofingView::reset() {
    _lastTempDrawn = -257.0;
    _lastIconState = OptionalBool();
    _lastTimeDrawn = -1000;
}