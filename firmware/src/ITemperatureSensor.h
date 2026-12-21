#pragma once

class ITemperatureSensor {
public:
    virtual ~ITemperatureSensor() = default;

    virtual void begin() = 0;
    virtual void update() = 0;
    virtual float getTemperature() const = 0;
    virtual void setSlowPolling(bool slowPolling) = 0;
};