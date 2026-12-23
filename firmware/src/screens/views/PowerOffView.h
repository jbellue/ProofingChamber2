#pragma once
#include "IBaseView.h"

class PowerOffView : public IBaseView {
public:
    explicit PowerOffView(IDisplayManager* display) : IBaseView(display) {}
    void start();
    void drawButtons(bool onCancelSelected);
};
