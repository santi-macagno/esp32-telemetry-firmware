#ifndef FIRMWARE_ESP32_INCLUDE_INPUTS_BUTTONS_HPP
#define FIRMWARE_ESP32_INCLUDE_INPUTS_BUTTONS_HPP

#include <cstdint>

#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace inputs
{
    /**
     * @brief Discrete actions representing a stable button transition.
     */
    enum class ButtonAction
    {
        PRESSED,
        RELEASED
    };

    /**
     * @brief Domain event data for a button interaction.
     */
    struct ButtonEvent
    {
        const char* buttonName;
        ButtonAction action;
        unsigned long timestamp;
    };

    /**
     * @brief Individual button state container for hardware tracking.
     */
    struct ButtonState
    {
        const char* name;
        uint8_t pin;
        bool lastSteadyState;
        bool lastDebounceState;
        unsigned long lastDebounceTime;
    };

    class ButtonReader
    {
    public:
        /**
         * @brief Construct a reader managing three software-debounced buttons.
         */
        explicit ButtonReader(uint8_t pinA, uint8_t pinB, uint8_t pinC, unsigned long debounceDelayMs);

#ifdef ARDUINO
        void begin() const;
        bool poll(ButtonEvent& event);
#endif

        static bool processDebounce(bool currentRead,
                                    ButtonState& state,
                                    unsigned long currentTime,
                                    unsigned long debounceDelayMs,
                                    ButtonAction& outAction);
        static ButtonEvent createEvent(const char* name, ButtonAction action, unsigned long timestamp);

    private:
        static constexpr uint8_t NUM_BUTTONS = 3;
        ButtonState buttons_[NUM_BUTTONS];
        unsigned long debounceDelayMs_;
    };

    inline ButtonReader::ButtonReader(uint8_t pinA, uint8_t pinB, uint8_t pinC, unsigned long debounceDelayMs)
        : debounceDelayMs_(debounceDelayMs)
    {
        // Initialize the array with the pull-up default state (HIGH).
        buttons_[0] = {"BUTTON_A", pinA, true, true, 0UL};
        buttons_[1] = {"BUTTON_B", pinB, true, true, 0UL};
        buttons_[2] = {"BUTTON_C", pinC, true, true, 0UL};
    }

#ifdef ARDUINO
    inline void ButtonReader::begin() const
    {
        for (uint8_t i = 0; i < NUM_BUTTONS; ++i)
        {
            pinMode(buttons_[i].pin, INPUT_PULLUP);

            // Correct false initial reads by syncing with the current state.
            const bool currentRead = digitalRead(buttons_[i].pin);
            const_cast<ButtonState&>(buttons_[i]).lastSteadyState = currentRead;
            const_cast<ButtonState&>(buttons_[i]).lastDebounceState = currentRead;
        }
    }

    inline bool ButtonReader::poll(ButtonEvent& event)
    {
        const unsigned long currentTime = millis();

        for (uint8_t i = 0; i < NUM_BUTTONS; ++i)
        {
            const bool currentRead = digitalRead(buttons_[i].pin);
            ButtonAction detectedAction;

            if (processDebounce(currentRead, buttons_[i], currentTime, debounceDelayMs_, detectedAction))
            {
                event = createEvent(buttons_[i].name, detectedAction, currentTime);
                return true; // Return the event immediately for ordered processing.
            }
        }
        return false;
    }
#endif

    inline bool ButtonReader::processDebounce(bool currentRead,
                                              ButtonState& state,
                                              unsigned long currentTime,
                                              unsigned long debounceDelayMs,
                                              ButtonAction& outAction)
    {
        // On any electrical fluctuation on the pin, reset the debounce window.
        if (currentRead != state.lastDebounceState)
        {
            state.lastDebounceTime = currentTime;
            state.lastDebounceState = currentRead;
        }

        // Once the signal stays stable beyond the configured window.
        if ((currentTime - state.lastDebounceTime) > debounceDelayMs)
        {
            if (currentRead != state.lastSteadyState)
            {
                state.lastSteadyState = currentRead;

                // INPUT_PULLUP: LOW means pressed (closed to GND), HIGH means released.
                outAction = (state.lastSteadyState == false) ? ButtonAction::PRESSED : ButtonAction::RELEASED;
                return true;
            }
        }
        return false;
    }

    inline ButtonEvent ButtonReader::createEvent(const char* name, ButtonAction action, unsigned long timestamp)
    {
        return {name, action, timestamp};
    }

} // namespace inputs

#endif // FIRMWARE_ESP32_INCLUDE_INPUTS_BUTTONS_HPP