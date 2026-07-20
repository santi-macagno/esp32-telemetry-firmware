#include "domain/event_serializer.hpp"
#include "domain/events.hpp"
#include <gtest/gtest.h>
#include <string>

namespace domain
{
    namespace
    {
        TEST(DomainEventsTest, CreatesValidButtonEvent)
        {
            const auto event = ButtonEvent::create(1, true, 123456UL);
            EXPECT_TRUE(event.isValid);
            EXPECT_EQ(event.buttonId, 1);
            EXPECT_TRUE(event.pressed);
        }

        TEST(DomainEventsTest, RejectsInvalidButtonEvent)
        {
            const auto event = ButtonEvent::create(0, false, 123456UL);
            EXPECT_FALSE(event.isValid);
        }

        TEST(DomainEventsTest, CreatesValidJoystickEvent)
        {
            const auto event = JoystickEvent::create(0.5f, -0.2f, "DOWN_RIGHT", 999888UL);
            EXPECT_TRUE(event.isValid);
            EXPECT_FLOAT_EQ(event.x, 0.5f);
            EXPECT_FLOAT_EQ(event.y, -0.2f);
        }

        TEST(DomainEventsTest, RejectsOutOfBoundsJoystickEvent)
        {
            const auto event = JoystickEvent::create(1.5f, -0.2f, "UNKNOWN", 999888UL);
            EXPECT_FALSE(event.isValid);
        }

        TEST(DomainEventsTest, SerializesButtonToJson)
        {
            const auto event = ButtonEvent::create(2, false, 987654UL);
            std::string json = EventSerializer::serialize(event, "esp32-gamepad-01");

            EXPECT_NE(json.find("\"deviceId\":\"esp32-gamepad-01\""), std::string::npos);
            EXPECT_NE(json.find("\"eventType\":\"BUTTON_RELEASE\""), std::string::npos);
            EXPECT_NE(json.find("\"buttonCode\":\"B\""), std::string::npos);
        }

        TEST(DomainEventsTest, SerializesJoystickToJson)
        {
            const auto event = JoystickEvent::create(-0.85f, 0.1f, "UP_LEFT", 123123UL);
            std::string json = EventSerializer::serialize(event, "esp32-gamepad-01");

            EXPECT_NE(json.find("\"deviceId\":\"esp32-gamepad-01\""), std::string::npos);
            EXPECT_NE(json.find("\"eventType\":\"JOYSTICK_MOVE\""), std::string::npos);
            EXPECT_NE(json.find("\"joystickX\":"), std::string::npos);
            EXPECT_NE(json.find("\"joystickY\":"), std::string::npos);
        }

        TEST(DomainEventsTest, SerializerHandlesInvalidEvents)
        {
            const auto invalidEvent = JoystickEvent::create(5.0f, 0.0f, "RIGHT", 111UL);
            std::string json = EventSerializer::serialize(invalidEvent);

            EXPECT_STREQ(json.c_str(), "{\"error\":\"invalid_event\"}");
        }
    } // namespace
} // namespace domain