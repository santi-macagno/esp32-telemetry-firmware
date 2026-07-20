#include "inputs/joystick.hpp"
#include <gtest/gtest.h>

namespace inputs
{
    namespace
    {
        TEST(JoystickReaderTest, NormalizesRawValuesToFloatRange)
        {
            EXPECT_FLOAT_EQ(JoystickReader::normalizeAxis(2048), 0.0f);
            EXPECT_FLOAT_EQ(JoystickReader::normalizeAxis(4095), 1.0f);
            EXPECT_FLOAT_EQ(JoystickReader::normalizeAxis(0), -1.0f);
        }

        TEST(JoystickReaderTest, ClampsOutOfRangeValues)
        {
            EXPECT_FLOAT_EQ(JoystickReader::normalizeAxis(5000), 1.0f);
            EXPECT_FLOAT_EQ(JoystickReader::normalizeAxis(-500), -1.0f);
        }

        TEST(JoystickReaderTest, AppliesDeadZoneCorrectly)
        {
            // Values inside the dead zone -> 0.
            EXPECT_FLOAT_EQ(JoystickReader::applyDeadZone(0.04f, 0.05f), 0.0f);
            EXPECT_FLOAT_EQ(JoystickReader::applyDeadZone(-0.03f, 0.05f), 0.0f);
            // Exactly at the edge -> 0.
            EXPECT_FLOAT_EQ(JoystickReader::applyDeadZone(0.05f, 0.05f), 0.0f);
            // Outside the dead zone -> rescaled: (val - dz) / (1 - dz).
            EXPECT_NEAR(JoystickReader::applyDeadZone(0.1f, 0.05f), 0.05f / 0.95f, 1e-5f);
            // Maximum -> exactly 1.0.
            EXPECT_FLOAT_EQ(JoystickReader::applyDeadZone(1.0f, 0.05f), 1.0f);
            // Negative mirror.
            EXPECT_NEAR(JoystickReader::applyDeadZone(-0.1f, 0.05f), -0.05f / 0.95f, 1e-5f);
            EXPECT_FLOAT_EQ(JoystickReader::applyDeadZone(-1.0f, 0.05f), -1.0f);
        }

        TEST(JoystickReaderTest, CalculatesDirectionProperly)
        {
            EXPECT_STREQ(JoystickReader::calculateDirection(0.0f, 0.0f), "CENTER");
            EXPECT_STREQ(JoystickReader::calculateDirection(0.8f, 0.0f), "RIGHT");
            // Negative Y = physically up (standard thumbstick: push UP -> rawY decreases).
            EXPECT_STREQ(JoystickReader::calculateDirection(0.0f, -1.0f), "UP");
            EXPECT_STREQ(JoystickReader::calculateDirection(0.0f, 1.0f), "DOWN");
            EXPECT_STREQ(JoystickReader::calculateDirection(0.5f, -0.5f), "UP_RIGHT");
            EXPECT_STREQ(JoystickReader::calculateDirection(-0.5f, -0.5f), "UP_LEFT");
            EXPECT_STREQ(JoystickReader::calculateDirection(-0.5f, 0.5f), "DOWN_LEFT");
        }

        TEST(JoystickReaderTest, DetectsSignificantChanges)
        {
            EXPECT_FALSE(JoystickReader::hasSignificantChange(0.5f, 0.5f, 0.51f, 0.5f, 0.02f));
            EXPECT_TRUE(JoystickReader::hasSignificantChange(0.5f, 0.5f, 0.53f, 0.5f, 0.02f));
            EXPECT_TRUE(JoystickReader::hasSignificantChange(0.5f, 0.5f, 0.5f, 0.47f, 0.02f));
        }

        TEST(JoystickReaderTest, BuildsEventPayload)
        {
            const JoystickEvent event = JoystickReader::createEvent(0.5f, -0.2f, "DOWN_RIGHT", 999888UL);
            EXPECT_STREQ(event.type, "JOYSTICK_MOVE");
            EXPECT_FLOAT_EQ(event.x, 0.5f);
            EXPECT_FLOAT_EQ(event.y, -0.2f);
            EXPECT_STREQ(event.direction, "DOWN_RIGHT");
            EXPECT_EQ(event.timestamp, 999888UL);
        }
    } // namespace
} // namespace inputs