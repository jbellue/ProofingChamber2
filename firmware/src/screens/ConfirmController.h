#pragma once

#include "BaseController.h"

// Base for screens that only ask for a Confirm/Cancel choice.
class ConfirmController : public BaseController {
public:
    const char* getScreenName() const override { return "Confirm"; }

protected:
    explicit ConfirmController(AppContext* ctx) : BaseController(ctx) {}

    // Toggles the selected button when the encoder moved. Returns true if the
    // caller should send the updated framebuffer.
    bool handleConfirmationInput(IInputManager* inputManager) {
        if (!inputManager ||
            inputManager->getEncoderDirection() == IInputManager::EncoderDirection::None) {
            return false;
        }
        _onCancelButton = !_onCancelButton;
        drawConfirmation(_onCancelButton);
        return true;
    }

    void resetConfirmation() { _onCancelButton = true; }
    bool isCancelSelected() const { return _onCancelButton; }

    virtual void drawConfirmation(bool onCancel) = 0;

    bool _onCancelButton = true;
};
