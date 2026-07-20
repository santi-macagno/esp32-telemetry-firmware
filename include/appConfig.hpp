#ifndef INCLUDE_APP_CONFIG_HPP
#define INCLUDE_APP_CONFIG_HPP

#include <stdint.h>

#ifdef ARDUINO
#include <Arduino.h>
// If LED_BUILTIN is still undefined after including Arduino, force it to 2.
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
#else
// For native tests.
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
#endif
namespace app
{

    /**
     * @brief Runtime configuration for the ESP32 firmware.
     *
     * This structure centralizes device identity, network settings,
     * GPIO selection, and polling intervals used by the application.
     */
    struct AppConfig
    {
        const char* wifiSsid;
        const char* wifiPassword;
        const char* backendBaseUrl;
        const char* deviceId;
        uint8_t ledPin;
        uint8_t potentiometerPin;
        uint8_t potentiometerThreshold;
        uint8_t joystickXPin;
        uint8_t joystickYPin;
        float joystickDeadZone;
        float joystickMoveThreshold;
        unsigned long ledPollIntervalMs;

        // Button configuration.
        uint8_t buttonAPin;
        uint8_t buttonBPin;
        uint8_t buttonCPin;
        unsigned long buttonDebounceIntervalMs;
    };

    /**
     * @brief Default firmware configuration.
     *
     * Replace these placeholder values with your local Wi-Fi credentials,
     * backend base URL, and device identifiers before deploying.
     */
    inline constexpr AppConfig CONFIG {
        "TU_SSID_AQUI",
        "TU_PASSWORD_AQUI",
        "http://IP_BACKEND:3000",
        "esp32-lab-01",
        LED_BUILTIN,
        32,     // potentiometerPin (ADC1)
        5,      // potentiometerThreshold
        34,     // joystickXPin (ADC1)
        35,     // joystickYPin (ADC1)
        0.15f,  // joystickDeadZone (15%)
        0.02f,  // joystickMoveThreshold
        3000UL, // ledPollIntervalMs
        4,      // buttonAPin
        5,      // buttonBPin
        18,     // buttonCPin
        50UL,   // buttonDebounceIntervalMs (50 ms window)
    };

} // namespace app

#endif // INCLUDE_APP_CONFIG_HPP
