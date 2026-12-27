#include "./WebServerService.h"
#include "../AppContext.h"
#include "../ITemperatureController.h"
#include "../ITemperatureSensor.h"
#include "../DebugUtils.h"
#include "WebPage.h"
#include "../screens/controllers/ProofingController.h"
#include "../screens/controllers/CoolingController.h"
#include "../ScreensManager.h"
#include <cmath>
#include <cstring>

namespace services {

WebServerService::WebServerService(AppContext* ctx)
    : _ctx(ctx) {
    // Don't create AsyncWebServer here - delays port 80 allocation
    // until after WiFi captive portal completes
}

void WebServerService::begin() {
    if (_started) {
        return;
    }
    // Create the server now, after WiFi connection is established
    // This avoids port conflict with WiFiManager captive portal
    if (!_server) {
        DEBUG_PRINTLN("Creating AsyncWebServer on port 80...");
        _server.reset(new AsyncWebServer(80));
        if (!_server) {
            DEBUG_PRINTLN("ERROR: Failed to create AsyncWebServer!");
            return;
        }
    }
    
    DEBUG_PRINTLN("Setting up WebSocket...");
    setupWebSocket();
    
    DEBUG_PRINTLN("Setting up web server routes...");
    setupRoutes();
    
    DEBUG_PRINTLN("Starting web server...");
    _server->begin();
    _started = true;
    DEBUG_PRINTLN("✓ Web server started successfully on port 80");
    DEBUG_PRINTLN("  Access via IP address or http://proofi.local");
}

void WebServerService::setupWebSocket() {
    if (!_server) return;
    
    _ws.reset(new AsyncWebSocket("/ws"));
    _ws->onEvent([this](AsyncWebSocket* server, AsyncWebSocketClient* client, 
                       AwsEventType type, void* arg, uint8_t* data, size_t len) {
        this->onWebSocketEvent(server, client, type, arg, data, len);
    });
    _server->addHandler(_ws.get());
}

void WebServerService::onWebSocketEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                                       AwsEventType type, void* arg, uint8_t* data, size_t len) {
    (void)server;
    (void)arg;
    (void)data;
    (void)len;
    switch (type) {
        case WS_EVT_CONNECT:
            DEBUG_PRINT("WebSocket client #");
            DEBUG_PRINT(client->id());
            DEBUG_PRINTLN(" connected");
            // The page is receive-only: let loop() send the initial state.
            _pendingClientId = client->id();
            _stateRequested = true;
            break;

        case WS_EVT_DISCONNECT:
            DEBUG_PRINT("WebSocket client #");
            DEBUG_PRINT(client->id());
            DEBUG_PRINTLN(" disconnected");
            break;

        case WS_EVT_ERROR:
            DEBUG_PRINT("WebSocket error from client #");
            DEBUG_PRINTLN(client->id());
            break;

        case WS_EVT_PONG:
            // Pong received
            break;
    }
}

void WebServerService::notifyStateChange() {
    // When controller state changes, immediately push to web view
    broadcastScreenState();
}

WebState WebServerService::collectState() const {
    WebState state;
    if (!_ctx) {
        return state;
    }

    state.temperature = _ctx->temperatureSensor ? _ctx->temperatureSensor->getTemperature() : -999.0f;
    const ITemperatureController::Mode mode = _ctx->tempController
        ? _ctx->tempController->getMode() : ITemperatureController::OFF;
    state.mode = (mode == ITemperatureController::HEATING) ? "heating"
               : (mode == ITemperatureController::COOLING) ? "cooling"
               : "off";
    state.screenName = (_ctx->screens && _ctx->screens->getActiveScreen())
        ? _ctx->screens->getActiveScreen()->getScreenName() : "";

    // Get timestamps for proofing and cooling (let client calculate elapsed/remaining)
    if (_ctx->proofingController && _ctx->proofingController->isActive()) {
        state.proofingStartTime = _ctx->proofingController->getStartTime();
    }
    if (_ctx->coolingController && _ctx->coolingController->isActive()) {
        state.coolingEndTime = _ctx->coolingController->getEndTime();
    }
    return state;
}

void WebServerService::broadcastScreenState() {
    if (!_ws || _ws->count() == 0) return;

    // Initial state for a newly connected client, sent from loop().
    if (_stateRequested) {
        _stateRequested = false;
        if (AsyncWebSocketClient* client = _ws->client(_pendingClientId)) {
            char output[256];
            if (formatWebStateJson(output, sizeof(output), collectState()) > 0) {
                client->text(output);
            }
        }
    }
    
    const WebState state = collectState();
    
    // Only broadcast if something actually changed
    const bool changed =
        fabsf(state.temperature - _lastBroadcast.temperature) > 0.1f ||
        strcmp(state.mode, _lastBroadcast.mode) != 0 ||
        strcmp(state.screenName, _lastBroadcast.screenName) != 0 ||
        state.proofingStartTime != _lastBroadcast.proofingStartTime ||
        state.coolingEndTime != _lastBroadcast.coolingEndTime;
    if (!changed) return;
    
    _lastBroadcast = state;
    char output[256];
    if (formatWebStateJson(output, sizeof(output), state) > 0) {
        _ws->textAll(output);
    }
}

void WebServerService::setupRoutes() {
    if (!_server) return;  // Safety check

    // Read-only status page. State is pushed over the WebSocket.
    _server->on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
        request->send_P(200, "text/html", kWebPageHtml);
    });
}

} // namespace services
