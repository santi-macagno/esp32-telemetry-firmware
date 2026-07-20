#include "network/networkClient.hpp"
#include "utils/logger.hpp"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>

auto constexpr HTTP_STATUS_OK = 200;
auto constexpr HTTP_STATUS_MULTIPLE_CHOICES = 300;

namespace network
{

    NetworkClient::NetworkClient(const app::AppConfig& config)
        : config_(config)
        , wifiManager_(config.wifiSsid, config.wifiPassword)
    {
    }

    void NetworkClient::begin()
    {
        wifiManager_.connect();
    }

    void NetworkClient::ensureWifiConnection()
    {
        wifiManager_.checkAndIntervalReconnect();
    }

    bool NetworkClient::isConnected() const
    {
        return wifiManager_.isConnected();
    }

    LedState NetworkClient::fetchLedState()
    {
        LedState nextState {false, false};

        if (!isConnected())
        {
            return nextState;
        }

        HTTPClient http;
        const String endpoint = String(config_.backendBaseUrl) + "/devices/" + config_.deviceId + "/led";

        if (!http.begin(endpoint))
        {
            utils::Logger::error("[ESP32] Could not open LED control endpoint.");
            return nextState;
        }

        const int statusCode = http.GET();
        const String responseBody = http.getString();
        http.end();

        if (statusCode < HTTP_STATUS_OK || statusCode >= HTTP_STATUS_MULTIPLE_CHOICES)
        {
            utils::Logger::error("[ESP32] LED state fetch failed. HTTP " + String(statusCode) + " body=" + responseBody);
            return nextState;
        }

        JsonDocument payload;
        const DeserializationError error = deserializeJson(payload, responseBody);
        if (error)
        {
            utils::Logger::error("[ESP32] LED state JSON parse failed.");
            return nextState;
        }

        nextState.enabled = payload["enabled"] | false;
        nextState.known = true;
        return nextState;
    }

} // namespace network
