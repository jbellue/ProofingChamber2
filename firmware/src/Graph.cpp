#include "Graph.h"

void Graph::configure(const int w, const int h, const float minValue, const float maxValue, bool drawAxes) {
    _width = min(w, MAX_GRAPH_WIDTH);
    _height = min(h, MAX_GRAPH_HEIGHT);
    _minValue = minValue;
    _maxValue = maxValue;
    _drawAxes = drawAxes;
    clear();
}

void Graph::addValueToAverage(const float value) {
    _sumForAverage += value;
    _countForAverage++;
}

void Graph::commitAverage(const float defaultValue) {
    // If no values were added, use the default value
    if (_countForAverage > 0) {
        const float average = _sumForAverage / _countForAverage;
        addPoint(average);
    }
    else {
        addPoint(defaultValue);
    }
    // Reset averaging
    _sumForAverage = 0;
    _countForAverage = 0;
}

void Graph::addPoint(float value) {
    if (_width == 0) {
        return;
    }
    _values[_currentIndex] = value;
    _currentIndex = (_currentIndex + 1) % _width;
}

void Graph::draw(IDisplayManager* display, const uint8_t xPos, uint8_t yPos) {
    if (!display || _width == 0 || _height == 0 || _maxValue <= _minValue) {
        return;
    }
    // Clear the graph area
    display->setDrawColor(0);
    display->drawBox(xPos, yPos, _width, _height);
    display->setDrawColor(1);
    uint8_t usableHeight = _height;

    // Draw axes
    if (_drawAxes) {
        display->drawFrame(xPos, yPos, _width, _height);
        usableHeight -= 2; // Adjust height for axes
        yPos++; // Offset by 1 to account for top border
    }

    // Draw data points
    for (uint8_t x = 0; x < _width; x++) {
        const uint8_t idx = (_currentIndex + x) % _width;
        const float val = _values[idx];
        if (val < -273.0) continue; // Skip invalid values
        float normalized = (val - _minValue) / (_maxValue - _minValue);
        if (normalized < 0.0f) normalized = 0.0f;
        if (normalized > 1.0f) normalized = 1.0f;
        const uint8_t y = yPos + usableHeight - 1 - static_cast<uint8_t>(normalized * (usableHeight - 1));

        // Draw point
        display->drawPixel(xPos + x, y);
    }
}

void Graph::clear() {
    // Initialize _values array with invalid temperature marker
    for (uint8_t i = 0; i < MAX_GRAPH_WIDTH; i++) {
        _values[i] = -274.0f;
    }
    _currentIndex = 0;
    _sumForAverage = 0;
    _countForAverage = 0;
}