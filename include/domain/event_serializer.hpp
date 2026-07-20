#ifndef FIRMWARE_ESP32_INCLUDE_DOMAIN_EVENT_SERIALIZER_HPP
#define FIRMWARE_ESP32_INCLUDE_DOMAIN_EVENT_SERIALIZER_HPP

#include "domain/events.hpp"
#include <ArduinoJson.h>
#include <string>

namespace domain
{
    class EventSerializer
    {
    public:
        // std::string compiles cleanly on both device and native test builds.
        static std::string serialize(const ButtonEvent& event, const char* deviceId = "")
        {
            if (!event.isValid)
                return "{\"error\":\"invalid_event\"}";

            const char* eventType = event.pressed ? "BUTTON_PRESS" : "BUTTON_RELEASE";
            const char* buttonCode = (event.buttonId == 1)   ? "A"
                                     : (event.buttonId == 2) ? "B"
                                     : (event.buttonId == 3) ? "C"
                                                             : "UNKNOWN";

            JsonDocument doc;
            doc["deviceId"] = deviceId;
            doc["eventType"] = eventType;
            doc["buttonCode"] = buttonCode;

            std::string output;
            serializeJson(doc, output);
            return output;
        }

        static std::string serialize(const JoystickEvent& event, const char* deviceId = "")
        {
            if (!event.isValid)
                return "{\"error\":\"invalid_event\"}";

            JsonDocument doc;
            doc["deviceId"] = deviceId;
            doc["eventType"] = "JOYSTICK_MOVE";
            doc["joystickX"] = event.x;
            doc["joystickY"] = event.y;

            std::string output;
            serializeJson(doc, output);
            return output;
        }

        static std::string serialize(const PotentiometerEvent& event, const char* deviceId = "")
        {
            if (!event.isValid)
                return "{\"error\":\"invalid_event\"}";

            JsonDocument doc;
            doc["deviceId"] = deviceId;
            doc["eventType"] = "POTENTIOMETER_CHANGE";
            doc["potentiometerValue"] = event.value;

            std::string output;
            serializeJson(doc, output);
            return output;
        }
    };
} // namespace domain

#endif // FIRMWARE_ESP32_INCLUDE_DOMAIN_EVENT_SERIALIZER_HPP