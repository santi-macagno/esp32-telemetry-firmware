#ifndef FIRMWARE_ESP32_INCLUDE_UTILS_LOGGER_HPP
#define FIRMWARE_ESP32_INCLUDE_UTILS_LOGGER_HPP

#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace utils
{
    class Logger
    {
    public:
        // Inline methods that inject the standardized level tags.
        static void info(const char* message);
        static void warning(const char* message);
        static void error(const char* message);

        // Overloads for Arduino String objects.
#ifdef ARDUINO
        static void info(const String& message);
        static void warning(const String& message);
        static void error(const String& message);
#endif

        // Formatting helper (enables native unit tests on PC).
        static const char* getLevelTag(const char* level);
    };

    inline const char* Logger::getLevelTag(const char* level)
    {
        return level; // Return the level for native test assertions.
    }

#ifdef ARDUINO
    inline void Logger::info(const char* message)
    {
        Serial.print("[INFO] ");
        Serial.println(message);
    }

    inline void Logger::warning(const char* message)
    {
        Serial.print("[WARNING] ");
        Serial.println(message);
    }

    inline void Logger::error(const char* message)
    {
        Serial.print("[ERROR] ");
        Serial.println(message);
    }

    inline void Logger::info(const String& message)
    {
        info(message.c_str());
    }

    inline void Logger::warning(const String& message)
    {
        warning(message.c_str());
    }

    inline void Logger::error(const String& message)
    {
        error(message.c_str());
    }
#endif

} // namespace utils

#endif // FIRMWARE_ESP32_INCLUDE_UTILS_LOGGER_HPP