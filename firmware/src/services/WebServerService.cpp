#include "./WebServerService.h"
#include "../AppContext.h"
#include "../ITemperatureController.h"
#include "../ITemperatureSensor.h"
#include "../DebugUtils.h"
#include "WebPage.h"
#include "../ProofiLogo.h"
#include "../utils/LogHistory.h"
#include "../screens/controllers/ProofingController.h"
#include "../screens/controllers/CoolingController.h"
#include <Update.h>
#include <cstdlib>
#include <cmath>
#include <cstring>

namespace services {

namespace {

constexpr unsigned long kOtaRebootDelayMs = 1500;
char gLogBroadcastTail[logging::kLogRecordsSize];

struct LogClientState {
    uint32_t cursor;
};

struct OtaUploadContext {
    bool active;
    bool failed;
    char error[96];
};

void setOtaError(OtaUploadContext* ctx, const char* error) {
    if (!ctx) return;
    ctx->failed = true;
    strlcpy(ctx->error, (error && error[0]) ? error : "erreur inconnue", sizeof(ctx->error));
    DEBUG_PRINT("OTA error: ");
    DEBUG_PRINTLN(error ? error : "unknown");
}

} // namespace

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

void WebServerService::update() {
    if (_logWs && _logWs->count() > 0) {
        const uint32_t latest = logging::latestSequence();
        for (AsyncWebSocketClient* client : _logWs->getClients()) {
            if (!client || client->status() != WS_CONNECTED || !client->_tempObject) {
                continue;
            }
            LogClientState* state = static_cast<LogClientState*>(client->_tempObject);
            if (state->cursor == latest) {
                continue;
            }

            uint32_t lastIncluded = state->cursor;
            logging::readRecords(state->cursor, gLogBroadcastTail,
                                 sizeof(gLogBroadcastTail), &lastIncluded);
            if (lastIncluded == state->cursor) {
                continue;
            }
            state->cursor = lastIncluded;
            client->text(gLogBroadcastTail);
        }
    }

    if (_otaRebootAt != 0 && static_cast<long>(millis() - _otaRebootAt) >= 0) {
        _otaRebootAt = 0;
        DEBUG_PRINTLN("OTA: firmware updated, rebooting");
        ESP.restart();
    }
}

void WebServerService::setupWebSocket() {
    if (!_server) return;
    
    _ws.reset(new AsyncWebSocket("/ws"));
    _ws->onEvent([this](AsyncWebSocket* server, AsyncWebSocketClient* client, 
                       AwsEventType type, void* arg, uint8_t* data, size_t len) {
        this->onWebSocketEvent(server, client, type, arg, data, len);
    });
    _server->addHandler(_ws.get());

    _logWs.reset(new AsyncWebSocket("/logs-ws"));
    _logWs->onEvent([](AsyncWebSocket* server, AsyncWebSocketClient* client,
                       AwsEventType type, void* arg, uint8_t* data, size_t len) {
        (void)server;
        (void)data;
        (void)len;
        if (type == WS_EVT_CONNECT) {
            AsyncWebServerRequest* request = static_cast<AsyncWebServerRequest*>(arg);
            uint32_t since = 0;
            if (request && request->hasArg("since")) {
                const String value = request->arg("since");
                char* end = nullptr;
                const unsigned long parsed = strtoul(value.c_str(), &end, 10);
                if (end != value.c_str()) {
                    since = static_cast<uint32_t>(parsed);
                }
            }

            LogClientState* state = static_cast<LogClientState*>(calloc(1, sizeof(LogClientState)));
            if (!state) {
                client->close();
                return;
            }
            state->cursor = since;
            client->_tempObject = state;
        } else if (type == WS_EVT_DISCONNECT) {
            if (client->_tempObject) {
                free(client->_tempObject);
                client->_tempObject = nullptr;
            }
        }
    });
    _server->addHandler(_logWs.get());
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
        AsyncWebServerResponse* response =
            request->beginResponse_P(200, "text/html", kWebPageHtml);
        response->addHeader("Cache-Control", "no-store");
        request->send(response);
    });

    // Read-only log viewer with a scrollable box and automatic refresh.
    _server->on("/logs", HTTP_GET, [](AsyncWebServerRequest* request) {
        AsyncWebServerResponse* response =
            request->beginResponse_P(200, "text/html", kLogPageHtml);
        response->addHeader("Cache-Control", "no-store");
        request->send(response);
    });

    // Shared brand artwork for the status page header and the browser tab.
    _server->on("/proofi.svg", HTTP_GET, [](AsyncWebServerRequest* request) {
        AsyncWebServerResponse* response =
            request->beginResponse_P(200, "image/svg+xml", kProofiLogoSvg);
        response->addHeader("Cache-Control", "no-store");
        request->send(response);
    });

    // Plain-text tail consumed by the log viewer.
    _server->on("/logs.txt", HTTP_GET, [](AsyncWebServerRequest* request) {
        char tail[logging::kLogTailSize];
        uint32_t sequence = 0;
        const size_t length = logging::readTail(tail, sizeof(tail), &sequence);
        AsyncWebServerResponse* response = request->beginResponse(
            200, "text/plain; charset=utf-8",
            length > 0 ? String(tail) : String("Aucun journal disponible.\n"));
        response->addHeader("Cache-Control", "no-store");
        response->addHeader("X-Log-Sequence", String(sequence));
        request->send(response);
    });

    // Browser-based firmware update. Multipart POST with a "firmware" file
    // part. This is independent of the active screen and of proofing state.
    _server->on("/update", HTTP_POST,
        [this](AsyncWebServerRequest* request) {
            handleOtaRequest(request);
        },
        [this](AsyncWebServerRequest* request, const String& filename, size_t index,
               uint8_t* data, size_t len, bool final) {
            handleOtaUpload(request, filename, index, data, len, final);
        });
}

void WebServerService::handleOtaRequest(AsyncWebServerRequest* request) {
    OtaUploadContext* ctx =
        static_cast<OtaUploadContext*>(request->_tempObject);
    String message;
    int status;

    if (!ctx) {
        status = 400;
        message = "Aucun firmware recu";
    } else if (ctx->failed) {
        status = 500;
        message = "Echec de la mise a jour : ";
        message += ctx->error[0] ? ctx->error : "erreur inconnue";
    } else if (ctx->active) {
        status = 400;
        message = "Transfert incomplet";
    } else {
        status = 200;
        message = "OK";
        _otaRebootAt = millis() + kOtaRebootDelayMs;
        if (_otaRebootAt == 0) {
            _otaRebootAt = 1;
        }
    }

    AsyncWebServerResponse* response =
        request->beginResponse(status, "text/plain", message);
    response->addHeader("Connection", "close");
    request->send(response);
}

void WebServerService::handleOtaUpload(AsyncWebServerRequest* request, const String& filename,
                                       size_t index, uint8_t* data, size_t len, bool final) {
    if (index == 0) {
        OtaUploadContext* ctx =
            static_cast<OtaUploadContext*>(calloc(1, sizeof(OtaUploadContext)));
        if (!ctx) {
            DEBUG_PRINTLN("OTA: cannot allocate upload context");
            return;
        }
        request->_tempObject = ctx;

        if (_otaRebootAt != 0 || Update.isRunning()) {
            setOtaError(ctx, "mise a jour deja en cours");
            return;
        }

        ctx->active = true;
        DEBUG_PRINT("OTA: upload started: ");
        DEBUG_PRINTLN(filename);

        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            ctx->active = false;
            setOtaError(ctx, Update.errorString());
            return;
        }

        request->onDisconnect([request]() {
            OtaUploadContext* disconnected =
                static_cast<OtaUploadContext*>(request->_tempObject);
            if (disconnected && disconnected->active) {
                Update.abort();
                disconnected->active = false;
                setOtaError(disconnected, "transfert interrompu");
                DEBUG_PRINTLN("OTA: transfer interrupted");
            }
        });
    }

    OtaUploadContext* ctx =
        static_cast<OtaUploadContext*>(request->_tempObject);
    if (!ctx || !ctx->active) {
        return;
    }

    if (len > 0) {
        if (Update.write(data, len) != len) {
            ctx->active = false;
            setOtaError(ctx, Update.errorString());
            return;
        }
    }

    if (final) {
        ctx->active = false;
        if (Update.end(true)) {
            DEBUG_PRINTLN("OTA: firmware received successfully");
        } else {
            setOtaError(ctx, Update.errorString());
        }
    }
}

} // namespace services
