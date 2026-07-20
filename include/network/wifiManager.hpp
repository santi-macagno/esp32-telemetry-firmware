#ifndef FIRMWARE_ESP32_INCLUDE_NETWORK_WIFI_MANAGER_HPP
#define FIRMWARE_ESP32_INCLUDE_NETWORK_WIFI_MANAGER_HPP

#include "utils/logger.hpp"
#include <cstdint>

#ifdef ARDUINO
#include <Arduino.h>
#include <WiFi.h>
#endif

namespace network
{
    class WifiManager
    {
    public:
        explicit WifiManager(const char* ssid, const char* password, unsigned long reconnectionIntervalMs = 5000UL);

#ifdef ARDUINO
        void connect();
        bool isConnected() const;
        void checkAndIntervalReconnect();
#endif

        bool shouldAttemptReconnection(bool currentStatus, unsigned long currentTime) const;
        void resetReconnectionTimer(unsigned long currentTime);

    private:
        const char* ssid_;
        const char* password_;
        unsigned long reconnectionIntervalMs_;

        unsigned long lastReconnectionAttemptAt_;
        bool wasConnectedLastCheck_;
    };

    inline WifiManager::WifiManager(const char* ssid, const char* password, unsigned long reconnectionIntervalMs)
        : ssid_(ssid)
        , password_(password)
        , reconnectionIntervalMs_(reconnectionIntervalMs)
        , lastReconnectionAttemptAt_(0UL)
        , wasConnectedLastCheck_(false)
    {
    }

#ifdef ARDUINO
    inline void WifiManager::connect()
    {

        if (WiFi.status() == WL_CONNECTED)
            return;

        utils::Logger::info("WiFi attempting connection...");
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid_, password_);

        uint8_t timeoutCounter = 0;
        while (WiFi.status() != WL_CONNECTED && timeoutCounter < 20)
        {
            delay(500);
            Serial.print(".");
            timeoutCounter++;
        }
        Serial.println("");

        if (WiFi.status() == WL_CONNECTED)
        {
            wasConnectedLastCheck_ = true;
            utils::Logger::info("WiFi connected. IP: " + WiFi.localIP().toString());
            Serial.println(WiFi.localIP());
        }
        else
        {
            wasConnectedLastCheck_ = false;
            utils::Logger::error("WiFi initial connection failed");
        }
    }

    inline bool WifiManager::isConnected() const
    {
        return WiFi.status() == WL_CONNECTED;
    }

    inline void WifiManager::checkAndIntervalReconnect()
    {
        const bool currentConnected = isConnected();
        const unsigned long currentTime = millis();

        if (!currentConnected && wasConnectedLastCheck_)
        {
            wasConnectedLastCheck_ = false;
            utils::Logger::warning("WiFi disconnected");
        }

        if (!currentConnected)
        {
            if (shouldAttemptReconnection(currentConnected, currentTime))
            {
                resetReconnectionTimer(currentTime);
                utils::Logger::info("Attempting reconnection...");
                WiFi.begin(ssid_, password_);
            }
        }
        else if (!wasConnectedLastCheck_)
        {
            wasConnectedLastCheck_ = true;
            utils::Logger::info("WiFi reconnected");
            Serial.println(WiFi.localIP());
        }
    }
#endif

    inline bool WifiManager::shouldAttemptReconnection(bool currentStatus, unsigned long currentTime) const
    {
        if (currentStatus)
            return false;
        return (currentTime - lastReconnectionAttemptAt_ >= reconnectionIntervalMs_) ||
               (lastReconnectionAttemptAt_ == 0UL);
    }

    inline void WifiManager::resetReconnectionTimer(unsigned long currentTime)
    {
        lastReconnectionAttemptAt_ = currentTime;
    }

} // namespace network

#endif // FIRMWARE_ESP32_INCLUDE_NETWORK_WIFI_MANAGER_HPP