#pragma once
#include "IWebServerService.h"
#include "../ITemperatureController.h"
#include <ESPAsyncWebServer.h>

// Forward declarations
struct AppContext;

namespace services {
    class WebServerService : public IWebServerService {
    public:
        explicit WebServerService(AppContext* ctx);
        ~WebServerService();
        void begin() override;
        
        // WebSocket for real-time data updates
        void broadcastScreenState() override;
        // Notify web view of state changes (web is a VIEW)
        void notifyStateChange() override;

    private:
        AppContext* _ctx;
        AsyncWebServer* _server;  // Pointer to delay port 80 allocation
        AsyncWebSocket* _ws;      // WebSocket for display updates
        bool _started = false;
        
        // State tracking to avoid redundant broadcasts
        struct LastBroadcastState {
            float temperature = -999.0f;
            ITemperatureController::Mode mode = ITemperatureController::OFF;
            String screenName;
            time_t proofingStartTime = 0;
            time_t coolingEndTime = 0;
        };
        LastBroadcastState _lastBroadcast;
        
        void setupRoutes();
        void setupWebSocket();
        void onWebSocketEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                            AwsEventType type, void* arg, uint8_t* data, size_t len);
        void sendStateToClient(AsyncWebSocketClient* client);
        LastBroadcastState collectState() const;
        String buildStateJson(const LastBroadcastState& state);
    };
}
