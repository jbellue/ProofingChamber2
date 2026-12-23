#pragma once
#include "INetworkService.h"
#include <memory>

// Forward declaration to avoid including WiFiManager.h in header
class WiFiManager;

namespace services {
    struct NetworkService : public INetworkService {
        NetworkService();
        ~NetworkService();
        
        bool autoConnect(const char* portalSsid = nullptr,
                 std::function<void(const char* apName)> onPortalStarted = nullptr) override;
        void resetSettings() override;
        void configureNtp(const char* timezone, const char* server1, const char* server2) override;
        
    private:
        std::unique_ptr<WiFiManager> _wifiManager;  // Keep WiFiManager alive as member variable
    };
}
