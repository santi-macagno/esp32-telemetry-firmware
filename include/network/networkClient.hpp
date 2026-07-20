#ifndef FIRMWARE_ESP32_INCLUDE_NETWORK_NETWORK_CLIENT_HPP
#define FIRMWARE_ESP32_INCLUDE_NETWORK_NETWORK_CLIENT_HPP

#include <Arduino.h>

#include "appConfig.hpp"
#include "network/wifiManager.hpp"

namespace network
{

    /**
     * @brief Result of the LED control query against the backend.
     */
    struct LedState
    {
        bool enabled;
        bool known;
    };

    /**
     * @brief Encapsulates Wi-Fi connectivity and backend HTTP communication.
     *
     * This class owns the infrastructure-facing responsibilities of the
     * firmware: connecting to the wireless network, uploading telemetry,
     * and retrieving remote actuator state.
     */
    class NetworkClient
    {
    public:
        /**
         * @brief Creates the client with shared firmware configuration.
         *
         * @param config Immutable firmware configuration.
         */
        explicit NetworkClient(const app::AppConfig& config);

        /**
         * @brief Performs initial network setup.
         */
        void begin();

        /**
         * @brief Reconnects to Wi-Fi when the device is offline.
         */
        void ensureWifiConnection();

        /**
         * @brief Indicates whether Wi-Fi is currently available.
         *
         * @return true When the ESP32 is connected to the access point.
         * @return false Otherwise.
         */
        bool isConnected() const;

        /**
         * @brief Fetches the desired LED state from the backend.
         *
         * @return LedState Parsed LED state response.
         */
        LedState fetchLedState();

    private:
        const app::AppConfig& config_;
        WifiManager wifiManager_;
    };

} // namespace network

#endif // FIRMWARE_ESP32_INCLUDE_NETWORK_NETWORK_CLIENT_HPP
