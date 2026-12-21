#include "./WebServerService.h"
#include "../AppContext.h"
#include "../ITemperatureController.h"
#include "../IInputManager.h"
#include "../DebugUtils.h"
#include "WebPage.h"
#include "../screens/controllers/ProofingController.h"
#include "../screens/controllers/CoolingController.h"
#include "../ScreensManager.h"
#include <cmath>

namespace services {

WebServerService::WebServerService(AppContext* ctx)
    : _ctx(ctx), _server(nullptr), _ws(nullptr) {
    // Don't create AsyncWebServer here - delays port 80 allocation
    // until after WiFi captive portal completes
}

WebServerService::~WebServerService() {
    if (_ws) {
        delete _ws;
        _ws = nullptr;
    }
    if (_server) {
        delete _server;
        _server = nullptr;
    }
}

void WebServerService::begin() {
    if (_started) {
        return;
    }
    // Create the server now, after WiFi connection is established
    // This avoids port conflict with WiFiManager captive portal
    if (!_server) {
        DEBUG_PRINTLN("Creating AsyncWebServer on port 80...");
        _server = new AsyncWebServer(80);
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
    
    _ws = new AsyncWebSocket("/ws");
    _ws->onEvent([this](AsyncWebSocket* server, AsyncWebSocketClient* client, 
                       AwsEventType type, void* arg, uint8_t* data, size_t len) {
        this->onWebSocketEvent(server, client, type, arg, data, len);
    });
    _server->addHandler(_ws);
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
            // The page is receive-only: send the initial state immediately.
            sendStateToClient(client);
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

WebServerService::LastBroadcastState WebServerService::collectState() const {
    LastBroadcastState state;
    if (!_ctx) {
        return state;
    }

    state.temperature = _ctx->input ? _ctx->input->getTemperature() : -999.0f;
    state.mode = _ctx->tempController ? _ctx->tempController->getMode() : ITemperatureController::OFF;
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

String WebServerService::buildStateJson(const LastBroadcastState& state) {
    const char* modeStr = "off";
    if (state.mode == ITemperatureController::HEATING) modeStr = "heating";
    else if (state.mode == ITemperatureController::COOLING) modeStr = "cooling";

    // Screen names are compile-time literals, so no JSON escaping is needed here.
    String output;
    output.reserve(160);
    output += "{\"temperature\":";
    output += String(state.temperature, 1);
    output += ",\"mode\":\"";
    output += modeStr;
    output += "\",\"screenName\":\"";
    output += state.screenName;
    output += "\"";

    // Send timestamps - let client calculate elapsed/remaining time
    if (state.proofingStartTime > 0) {
        output += ",\"proofingStartTime\":";
        output += String(static_cast<long>(state.proofingStartTime));
    }
    if (state.coolingEndTime > 0) {
        output += ",\"coolingEndTime\":";
        output += String(static_cast<long>(state.coolingEndTime));
    }
    output += "}";
    return output;
}

void WebServerService::broadcastScreenState() {
    if (!_ws || _ws->count() == 0) return;
    
    const LastBroadcastState state = collectState();
    
    // Only broadcast if something actually changed
    const bool changed =
        fabsf(state.temperature - _lastBroadcast.temperature) > 0.1f ||
        state.mode != _lastBroadcast.mode ||
        state.screenName != _lastBroadcast.screenName ||
        state.proofingStartTime != _lastBroadcast.proofingStartTime ||
        state.coolingEndTime != _lastBroadcast.coolingEndTime;
    if (!changed) return;
    
    _lastBroadcast = state;
    _ws->textAll(buildStateJson(state));
}

void WebServerService::sendStateToClient(AsyncWebSocketClient* client) {
    if (!_ws || !client) return;
    client->text(buildStateJson(collectState()));  // Send to specific client only
}

void WebServerService::setupRoutes() {
    if (!_server) return;  // Safety check

    // Read-only status page. State is pushed over the WebSocket.
    _server->on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
        request->send_P(200, "text/html", kWebPageHtml);
    });
}

} // namespace services
