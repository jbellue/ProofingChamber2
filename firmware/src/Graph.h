#pragma once
#include <Arduino.h>
#include "IDisplayManager.h"

// Maximum dimensions for the entire application
#define MAX_GRAPH_WIDTH  128
#define MAX_GRAPH_HEIGHT 32

class Graph {
public:
    // Configure graph for current use
    void configure(const int width, const int height, const float minValue, const float maxValue, bool drawAxes = false);

    // Add a value to be averaged
    void addValueToAverage(const float value);

    // Calculate average and add it as a point
    void commitAverage(const float defaultValue);

    // Add a data point directly (no averaging)
    void addPoint(const float value);

    // Draw the graph
    void draw(IDisplayManager* display, const uint8_t xPos, uint8_t yPos);

    // Clear the graph
    void clear();

private:
    uint8_t _width = 0;             // Current dimensions
    uint8_t _height = 0;
    bool _drawAxes = false;         // Draw axis or not
    float _minValue = 0;            // Value range
    float _maxValue = 0;
    uint8_t _currentIndex = 0;      // Current position in circular buffer
    float _values[MAX_GRAPH_WIDTH] = {}; // Circular buffer for values

    // Averaging support
    float _sumForAverage = 0;
    uint16_t _countForAverage = 0;
};