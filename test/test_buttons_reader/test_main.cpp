#include "inputs/buttons.hpp"
#include <gtest/gtest.h>

namespace inputs
{
    namespace
    {
        // Same debounce value used in production.
        constexpr unsigned long DEBOUNCE_DELAY = 50UL;

        // Helper to build a clean mock button state (INPUT_PULLUP default = true/HIGH).
        ButtonState createMockButton(const char* name, uint8_t pin)
        {
            return {name, pin, true, true, 0UL};
        }

        // Detect a stable press (falling edge: HIGH to LOW).
        TEST(ButtonReaderTest, DetectsStableButtonPress)
        {
            ButtonState button = createMockButton("BUTTON_A", 4);
            ButtonAction action;
            unsigned long currentTime = 0UL;

            // 1. User presses the button (physical read = false / LOW).
            // No event yet: still inside the debounce window.
            bool eventTriggered = ButtonReader::processDebounce(false, button, currentTime, DEBOUNCE_DELAY, action);
            EXPECT_FALSE(eventTriggered);

            // 2. Advance time exactly to the limit (50 ms). Still no event.
            currentTime = 50UL;
            eventTriggered = ButtonReader::processDebounce(false, button, currentTime, DEBOUNCE_DELAY, action);
            EXPECT_FALSE(eventTriggered);

            // 3. Debounce window elapses with a stable signal (> 50 ms).
            currentTime = 51UL;
            eventTriggered = ButtonReader::processDebounce(false, button, currentTime, DEBOUNCE_DELAY, action);

            // Should return true and report the action as PRESSED.
            EXPECT_TRUE(eventTriggered);
            EXPECT_EQ(action, ButtonAction::PRESSED);
        }

        // Detect a stable release (rising edge: LOW to HIGH).
        TEST(ButtonReaderTest, DetectsStableButtonRelease)
        {
            // Start from a button that was already stably pressed (false / LOW).
            ButtonState button = {"BUTTON_B", 5, false, false, 0UL};
            ButtonAction action;
            unsigned long currentTime = 100UL;

            // 1. User releases the button (physical read = true / HIGH).
            bool eventTriggered = ButtonReader::processDebounce(true, button, currentTime, DEBOUNCE_DELAY, action);
            EXPECT_FALSE(eventTriggered);

            // 2. The debounce window elapses.
            currentTime = 151UL;
            eventTriggered = ButtonReader::processDebounce(true, button, currentTime, DEBOUNCE_DELAY, action);

            // Should return true and report the action as RELEASED.
            EXPECT_TRUE(eventTriggered);
            EXPECT_EQ(action, ButtonAction::RELEASED);
        }

        // Reject bouncing (simulated mechanical debounce).
        TEST(ButtonReaderTest, FiltersOutMechanicalBouncingNoise)
        {
            ButtonState button = createMockButton("BUTTON_C", 18);
            ButtonAction action;
            unsigned long currentTime = 10UL;

            // Electrical noise: the pin flips quickly between pressed and released.
            ButtonReader::processDebounce(false, button, currentTime, DEBOUNCE_DELAY, action); // Noisy press.

            currentTime = 20UL; // 10 ms later it bounces to released.
            ButtonReader::processDebounce(true, button, currentTime, DEBOUNCE_DELAY, action);

            currentTime = 30UL; // Falls back to pressed.
            ButtonReader::processDebounce(false, button, currentTime, DEBOUNCE_DELAY, action);

            currentTime = 70UL; // 40 ms since the last electrical change (below the 50 ms debounce).
            bool eventTriggered = ButtonReader::processDebounce(false, button, currentTime, DEBOUNCE_DELAY, action);
            EXPECT_FALSE(eventTriggered); // Noise reset the timer, so no event should fire.

            currentTime = 81UL; // 51 ms of stability since the last fluctuation (at t=30).
            eventTriggered = ButtonReader::processDebounce(false, button, currentTime, DEBOUNCE_DELAY, action);

            EXPECT_TRUE(eventTriggered); // Emits a single valid event once the signal settles.
            EXPECT_EQ(action, ButtonAction::PRESSED);
        }

        // Multiple buttons and event payload identification.
        TEST(ButtonReaderTest, CreatesButtonEventPayload)
        {
            // Check the event structure for BUTTON_A (pressed).
            ButtonEvent pressEvent = ButtonReader::createEvent("BUTTON_A", ButtonAction::PRESSED, 12345UL);
            EXPECT_STREQ(pressEvent.buttonName, "BUTTON_A");
            EXPECT_EQ(pressEvent.action, ButtonAction::PRESSED);
            EXPECT_EQ(pressEvent.timestamp, 12345UL);

            // Check the event structure for BUTTON_C (released).
            ButtonEvent releaseEvent = ButtonReader::createEvent("BUTTON_C", ButtonAction::RELEASED, 54321UL);
            EXPECT_STREQ(releaseEvent.buttonName, "BUTTON_C");
            EXPECT_EQ(releaseEvent.action, ButtonAction::RELEASED);
            EXPECT_EQ(releaseEvent.timestamp, 54321UL);
        }

        TEST(ButtonReaderTest, SupportsMultipleButtonIdentifiers)
        {
            ButtonEvent eventA = ButtonReader::createEvent("BUTTON_A", ButtonAction::PRESSED, 1UL);

            ButtonEvent eventB = ButtonReader::createEvent("BUTTON_B", ButtonAction::PRESSED, 1UL);

            ButtonEvent eventC = ButtonReader::createEvent("BUTTON_C", ButtonAction::PRESSED, 1UL);

            EXPECT_STRNE(eventA.buttonName, eventB.buttonName);
            EXPECT_STRNE(eventA.buttonName, eventC.buttonName);
            EXPECT_STRNE(eventB.buttonName, eventC.buttonName);
        }
    } // namespace
} // namespace inputs