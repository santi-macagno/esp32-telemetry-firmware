#ifndef FIRMWARE_ESP32_INCLUDE_NETWORK_TELEMETRY_CLIENT_HPP
#define FIRMWARE_ESP32_INCLUDE_NETWORK_TELEMETRY_CLIENT_HPP

#include "appConfig.hpp"
#include "domain/event_serializer.hpp"
#include "domain/events.hpp"
#include <string>

#ifdef ARDUINO
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#endif

namespace network
{
    enum class HttpResult
    {
        SUCCESS,
        CLIENT_ERROR,
        SERVER_ERROR,
        TIMEOUT_OR_NET
    };

    class TelemetryClient
    {
    public:
        static constexpr int MAX_RETRIES = 3;
        static constexpr unsigned long TIMEOUT_MS = 2000;
        static constexpr const char* ENDPOINT = "/events";

        explicit TelemetryClient(const app::AppConfig& config)
            : config_(config)
        {
        }

        bool sendEvent(const domain::JoystickEvent& event) const
        {
            if (!event.isValid)
                return false;

            std::string payload = domain::EventSerializer::serialize(event, config_.deviceId);
            return executeWithRetries(payload);
        }

        bool sendEvent(const domain::ButtonEvent& event) const
        {
            if (!event.isValid)
                return false;

            std::string payload = domain::EventSerializer::serialize(event, config_.deviceId);
            return executeWithRetries(payload);
        }

        bool sendEvent(const domain::PotentiometerEvent& event) const
        {
            if (!event.isValid)
                return false;

            std::string payload = domain::EventSerializer::serialize(event, config_.deviceId);
            return executeWithRetries(payload);
        }

        static HttpResult categorizeStatusCode(int httpCode)
        {
            if (httpCode >= 200 && httpCode < 300)
                return HttpResult::SUCCESS;
            if (httpCode >= 400 && httpCode < 500)
                return HttpResult::CLIENT_ERROR;
            if (httpCode >= 500 && httpCode < 600)
                return HttpResult::SERVER_ERROR;
            return HttpResult::TIMEOUT_OR_NET;
        }

    protected:
        // Signature uses std::string so tests can override it easily.
        virtual int performPost(const std::string& url, const std::string& payload) const
        {
#ifdef ARDUINO
            if (WiFi.status() != WL_CONNECTED)
            {
                Serial.println("[Telemetry] Abort: WiFi no conectado.");
                return -1;
            }

            HTTPClient http;
            // .c_str() converts std::string to the const char* HTTPClient expects.
            http.begin(url.c_str());
            http.addHeader("Content-Type", "application/json");
            http.setTimeout(TIMEOUT_MS);

            Serial.print("[Telemetry] POST URL: ");
            Serial.println(url.c_str());

            Serial.print("[Telemetry] Payload: ");
            Serial.println(payload.c_str());

            int httpCode = http.POST(payload.c_str());

            String responseBody = http.getString();

            Serial.print("[Telemetry] Response Body: ");
            Serial.println(responseBody);

            if (httpCode < 0)
            {
                Serial.print("[Telemetry] Falla de red: ");
                Serial.println(http.errorToString(httpCode));
            }
            else
            {
                Serial.print("[Telemetry] Respuesta Backend: ");
                Serial.println(httpCode);
            }

            http.end();
            return httpCode;
#else
            return -1; // Default mock for native tests.
#endif
        }

        virtual void delayMs(unsigned long ms) const
        {
#ifdef ARDUINO
            delay(ms);
#endif
        }

    private:
        const app::AppConfig& config_;

        bool executeWithRetries(const std::string& payload) const
        {
            std::string url = std::string(config_.backendBaseUrl) + ENDPOINT;

            for (int attempt = 1; attempt <= MAX_RETRIES; ++attempt)
            {
                int httpCode = performPost(url, payload);
                HttpResult result = categorizeStatusCode(httpCode);

                if (result == HttpResult::SUCCESS)
                {
                    return true;
                }

                if (result == HttpResult::CLIENT_ERROR)
                {
#ifdef ARDUINO // Hidden from native tests.
                    Serial.println("[Telemetry] El Backend rechazó el payload (Error 4xx). Descartando.");
#endif
                    return false;
                }

                if (attempt < MAX_RETRIES)
                {
#ifdef ARDUINO
                    Serial.print("[Telemetry] Intento ");
                    Serial.print(attempt);
                    Serial.println(" fallido. Reintentando...");
#endif
                    delayMs(1000 * attempt);
                }
            }

#ifdef ARDUINO
            Serial.println("[Telemetry] Evento descartado tras superar límite de reintentos.");
#endif
            return false;
        }
    };

} // namespace network

#endif // FIRMWARE_ESP32_INCLUDE_NETWORK_TELEMETRY_CLIENT_HPP