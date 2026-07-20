#ifndef FIRMWARE_ESP32_INCLUDE_INPUTS_POTENTIOMETER_HPP
#define FIRMWARE_ESP32_INCLUDE_INPUTS_POTENTIOMETER_HPP

#include <cstdint>

#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace inputs
{

    /**
     * @brief Structured event emitted when the potentiometer changes significantly.
     */
    struct PotentiometerEvent
    {
        const char* type;
        int rawValue;
        unsigned long timestamp;
    };

    /**
     * @brief Reads and tracks an analog potentiometer input independently.
     */
    class PotentiometerReader
    {
    public:
        static constexpr int ADC_MIN_VALUE = 0;
        static constexpr int ADC_MAX_VALUE = 4095;
        static constexpr int NORMALIZED_MIN_VALUE = 0;
        static constexpr int NORMALIZED_MAX_VALUE = 100;
        static constexpr int DEFAULT_CHANGE_THRESHOLD = 2;
        static constexpr const char* EVENT_TYPE = "POTENTIOMETER_CHANGE";

        explicit PotentiometerReader(uint8_t pin, int changeThreshold = DEFAULT_CHANGE_THRESHOLD);

#ifdef ARDUINO
        /**
         * @brief Configures the potentiometer pin for analog reads.
         */
        void begin() const;

        /**
         * @brief Reads the current potentiometer value and emits an event when needed.
         *
         * @param event Output event when a significant change is detected.
         * @return true When a new event is produced.
         * @return false When the value remains within the configured tolerance.
         */
        bool poll(PotentiometerEvent& event);
#endif

        /**
         * @brief Normalizes a raw ADC reading into a 0-100 range.
         */
        static int normalizeRawValue(int rawValue);

        /**
         * @brief Checks whether the delta between two readings is significant.
         */
        static bool hasSignificantChange(int previousNormalizedValue, int currentNormalizedValue, int threshold);

        /**
         * @brief Builds a JSON-friendly event payload.
         */
        static PotentiometerEvent createEvent(int rawValue, unsigned long timestamp);

    private:
        uint8_t pin_;
        int changeThreshold_;
        bool hasLastNormalizedValue_;
        int lastNormalizedValue_;
    };

    inline PotentiometerReader::PotentiometerReader(uint8_t pin, int changeThreshold)
        : pin_(pin)
        , changeThreshold_(changeThreshold)
        , hasLastNormalizedValue_(false)
        , lastNormalizedValue_(0)
    {
    }

#ifdef ARDUINO
    inline void PotentiometerReader::begin() const
    {
        pinMode(pin_, INPUT);
        analogReadResolution(12);
    }

    inline bool PotentiometerReader::poll(PotentiometerEvent& event)
    {
        const int rawValue = analogRead(pin_);
        const int normalizedValue = normalizeRawValue(rawValue);

        if (!hasLastNormalizedValue_)
        {
            hasLastNormalizedValue_ = true;
            lastNormalizedValue_ = normalizedValue;
            return false;
        }

        if (!hasSignificantChange(lastNormalizedValue_, normalizedValue, changeThreshold_))
        {
            return false;
        }

        lastNormalizedValue_ = normalizedValue;
        event = createEvent(rawValue, millis());
        return true;
    }
#endif

    inline int PotentiometerReader::normalizeRawValue(int rawValue)
    {
        if (rawValue <= ADC_MIN_VALUE)
        {
            return NORMALIZED_MIN_VALUE;
        }

        if (rawValue >= ADC_MAX_VALUE)
        {
            return NORMALIZED_MAX_VALUE;
        }

        return static_cast<int>(((static_cast<long>(rawValue) * NORMALIZED_MAX_VALUE) + (ADC_MAX_VALUE / 2)) /
                                ADC_MAX_VALUE);
    }

    inline bool
    PotentiometerReader::hasSignificantChange(int previousNormalizedValue, int currentNormalizedValue, int threshold)
    {
        const int change = currentNormalizedValue - previousNormalizedValue;
        return change >= threshold || change <= -threshold;
    }

    inline PotentiometerEvent PotentiometerReader::createEvent(int rawValue, unsigned long timestamp)
    {
        return {
            EVENT_TYPE,
            rawValue,
            timestamp,
        };
    }

} // namespace inputs

#endif // FIRMWARE_ESP32_INCLUDE_INPUTS_POTENTIOMETER_HPP