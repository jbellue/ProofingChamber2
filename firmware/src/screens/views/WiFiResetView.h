#pragma once
#include "IBaseView.h"

class WiFiResetView : public IBaseView {
public:
    explicit WiFiResetView(IDisplayManager* display) : IBaseView(display) {}
    void showResetMessage();
    void start();
    void drawButtons(bool onCancelSelected);
};
