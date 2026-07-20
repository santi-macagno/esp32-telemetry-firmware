#ifndef FIRMWARE_ESP32_INCLUDE_DOMAIN_EVENTS_HPP
#define FIRMWARE_ESP32_INCLUDE_DOMAIN_EVENTS_HPP

#include <cstdint>

namespace domain
{
    // Base structure shared by all events.
    struct BaseEvent
    {
        unsigned long timestamp;
        bool isValid; // Used to reject events with anomalous data.
    };

    // Button event model.
    struct ButtonEvent : public BaseEvent
    {
        uint8_t buttonId;
        bool pressed;

        static ButtonEvent create(uint8_t id, bool isPressed, unsigned long ts)
        {
            ButtonEvent e;
            e.timestamp = ts;
            e.buttonId = id;
            e.pressed = isPressed;

            // Validation: ID 0 is not a valid button on our hardware.
            e.isValid = (id > 0);

            return e;
        }
    };

    // Joystick event model.
    struct JoystickEvent : public BaseEvent
    {
        float x;
        float y;
        const char* direction;

        static JoystickEvent create(float xVal, float yVal, const char* dir, unsigned long ts)
        {
            JoystickEvent e;
            e.timestamp = ts;
            e.x = xVal;
            e.y = yVal;
            e.direction = dir;

            // Validation: normalized coordinates must fall within [-1.0, 1.0].
            e.isValid = (xVal >= -1.0f && xVal <= 1.0f) && (yVal >= -1.0f && yVal <= 1.0f);

            return e;
        }
    };

    // Potentiometer event model — 0-1023 (10-bit) value matching the backend DTO.
    struct PotentiometerEvent : public BaseEvent
    {
        int value; // 0-1023 (12-bit ADC rawValue divided by 4).

        static PotentiometerEvent create(int rawValue, unsigned long ts)
        {
            PotentiometerEvent e;
            e.timestamp = ts;
            e.value = rawValue / 4; // Map 12-bit (0-4095) to 10-bit (0-1023).
            e.isValid = (rawValue >= 0 && rawValue <= 4095);
            return e;
        }
    };

} // namespace domain

#endif // FIRMWARE_ESP32_INCLUDE_DOMAIN_EVENTS_HPP