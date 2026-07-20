#ifndef FIRMWARE_ESP32_INCLUDE_INPUTS_JOYSTICK_HPP
#define FIRMWARE_ESP32_INCLUDE_INPUTS_JOYSTICK_HPP

#include <cmath>
#include <cstdint>

#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace inputs
{
    struct JoystickEvent
    {
        const char* type;
        float x;
        float y;
        const char* direction;
        unsigned long timestamp;
    };

    class JoystickReader
    {
    public:
        static constexpr int ADC_CENTER_VALUE = 2048;
        static constexpr float AXIS_MIN_VALUE = -1.0f;
        static constexpr float AXIS_MAX_VALUE = 1.0f;
        static constexpr const char* EVENT_TYPE = "JOYSTICK_MOVE";

        explicit JoystickReader(uint8_t pinX, uint8_t pinY, float deadZone, float moveThreshold);

#ifdef ARDUINO
        void begin() const;
        bool poll(JoystickEvent& event);
#endif

        static float normalizeAxis(int rawValue);
        static float applyDeadZone(float normalizedValue, float deadZone);
        static const char* calculateDirection(float x, float y);
        static bool hasSignificantChange(float prevX, float prevY, float currentX, float currentY, float threshold);
        static JoystickEvent createEvent(float x, float y, const char* direction, unsigned long timestamp);

    private:
        uint8_t pinX_;
        uint8_t pinY_;
        float deadZone_;
        float moveThreshold_;

        bool hasLastPosition_;
        float lastX_;
        float lastY_;
    };

    inline JoystickReader::JoystickReader(uint8_t pinX, uint8_t pinY, float deadZone, float moveThreshold)
        : pinX_(pinX)
        , pinY_(pinY)
        , deadZone_(deadZone)
        , moveThreshold_(moveThreshold)
        , hasLastPosition_(false)
        , lastX_(0.0f)
        , lastY_(0.0f)
    {
    }

#ifdef ARDUINO
    inline void JoystickReader::begin() const
    {
        pinMode(pinX_, INPUT);
        pinMode(pinY_, INPUT);
    }

    inline bool JoystickReader::poll(JoystickEvent& event)
    {
        const int rawX = analogRead(pinX_);
        const int rawY = analogRead(pinY_);

        float normX = applyDeadZone(normalizeAxis(rawX), deadZone_);
        float normY = applyDeadZone(normalizeAxis(rawY), deadZone_);

        if (!hasLastPosition_)
        {
            hasLastPosition_ = true;
            lastX_ = normX;
            lastY_ = normY;
            return false;
        }

        if (!hasSignificantChange(lastX_, lastY_, normX, normY, moveThreshold_))
        {
            return false;
        }

        lastX_ = normX;
        lastY_ = normY;

        const char* direction = calculateDirection(normX, normY);
        event = createEvent(normX, normY, direction, millis());
        return true;
    }
#endif

    inline float JoystickReader::normalizeAxis(int rawValue)
    {
        float norm;

        if (rawValue >= ADC_CENTER_VALUE)
        {
            // Positive range: 2048..4095 spans 2047 steps.
            norm = (static_cast<float>(rawValue) - ADC_CENTER_VALUE) / 2047.0f;
        }
        else
        {
            // Negative range: 0..2047 spans 2048 steps.
            norm = (static_cast<float>(rawValue) - ADC_CENTER_VALUE) / static_cast<float>(ADC_CENTER_VALUE);
        }

        // Safety clamps in case the ADC reads noise outside the 0-4095 range.
        if (norm < AXIS_MIN_VALUE)
            return AXIS_MIN_VALUE;
        if (norm > AXIS_MAX_VALUE)
            return AXIS_MAX_VALUE;

        return norm;
    }

    inline float JoystickReader::applyDeadZone(float normalizedValue, float deadZone)
    {
        const float absVal = std::abs(normalizedValue);
        if (absVal < deadZone)
            return 0.0f;
        // Rescale the outer range [deadZone, 1.0] to [0.0, 1.0] to avoid the abrupt
        // jump from 0 to deadZone that would otherwise happen at the edge.
        const float sign = (normalizedValue >= 0.0f) ? 1.0f : -1.0f;
        return sign * (absVal - deadZone) / (1.0f - deadZone);
    }

    inline const char* JoystickReader::calculateDirection(float x, float y)
    {
        // On standard thumbstick modules (KY-023, PS2-style), pushing physically
        // UP moves the wiper toward GND -> rawY decreases -> normY < 0.
        // That is why "UP" corresponds to y < 0, not y > 0.
        if (x == 0.0f && y == 0.0f)
            return "CENTER";
        if (x > 0.0f && y == 0.0f)
            return "RIGHT";
        if (x < 0.0f && y == 0.0f)
            return "LEFT";
        if (x == 0.0f && y < 0.0f)
            return "UP";
        if (x == 0.0f && y > 0.0f)
            return "DOWN";
        if (x > 0.0f && y < 0.0f)
            return "UP_RIGHT";
        if (x < 0.0f && y < 0.0f)
            return "UP_LEFT";
        if (x > 0.0f && y > 0.0f)
            return "DOWN_RIGHT";
        /* if (x < 0.0f && y > 0.0f) */ return "DOWN_LEFT";
    }

    inline bool
    JoystickReader::hasSignificantChange(float prevX, float prevY, float currentX, float currentY, float threshold)
    {
        return std::abs(currentX - prevX) >= threshold || std::abs(currentY - prevY) >= threshold;
    }

    inline JoystickEvent JoystickReader::createEvent(float x, float y, const char* direction, unsigned long timestamp)
    {
        return {EVENT_TYPE, x, y, direction, timestamp};
    }

} // namespace inputs

#endif // FIRMWARE_ESP32_INCLUDE_INPUTS_JOYSTICK_HPP