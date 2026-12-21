#pragma once
#include <stdint.h>
#include <functional>

namespace services {
    static constexpr char NTP_SERVER_PRIMARY[] = "pool.ntp.org";
    static constexpr char NTP_SERVER_SECONDARY[] = "time.nist.gov";

    struct INetworkService {
        virtual ~INetworkService() {}
        virtual bool autoConnect(const char* portalSsid = nullptr,
                     std::function<void(const char* apName)> onPortalStarted = nullptr) = 0;
        virtual void resetSettings() = 0;
        virtual void configureNtp(const char* timezone,
                                  const char* server1 = NTP_SERVER_PRIMARY,
                                  const char* server2 = NTP_SERVER_SECONDARY) = 0;
    };
}
