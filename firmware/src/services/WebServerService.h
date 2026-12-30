#pragma once
#include "IWebServerService.h"
#include "WebState.h"
#include "../ITemperatureController.h"
#include <ESPAsyncWebServer.h>
#include <memory>

// Forward declarations
struct AppContext;

namespace services {
    class WebServerService : public IWebServerService {
    public:
        explicit WebServerService(AppContext* ctx);
        ~WebServerService() = default;
        void begin() override;
        void update() override;
        
        // WebSocket for real-time data updates
        void broadcastScreenState() override;
        // Notify web view of state changes (web is a VIEW)
        void notifyStateChange() override;

    private:
        AppContext* _ctx;
        std::unique_ptr<AsyncWebServer> _server;  // Allocated after Wi-Fi is up
        std::unique_ptr<AsyncWebSocket> _ws;      // WebSocket for display updates
        std::unique_ptr<AsyncWebSocket> _logWs;   // Push stream of log updates
        bool _started = false;
        volatile bool _stateRequested = false;
        volatile uint32_t _pendingClientId = 0;
        unsigned long _otaRebootAt = 0;
        
        // State tracking to avoid redundant broadcasts
        WebState _lastBroadcast;
        
        void setupRoutes();
        void setupWebSocket();
        void onWebSocketEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                            AwsEventType type, void* arg, uint8_t* data, size_t len);
        void handleOtaRequest(AsyncWebServerRequest* request);
        void handleOtaUpload(AsyncWebServerRequest* request, const String& filename,
                             size_t index, uint8_t* data, size_t len, bool final);
        WebState collectState() const;
    };
}
