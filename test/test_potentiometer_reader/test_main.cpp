#include <gtest/gtest.h>

#include "inputs/potentiometer.hpp"

namespace inputs
{
    namespace
    {

        TEST(PotentiometerReaderTest, NormalizesRawValuesToPercentageRange)
        {
            EXPECT_EQ(PotentiometerReader::normalizeRawValue(0), 0);
            EXPECT_EQ(PotentiometerReader::normalizeRawValue(2048), 50);
            EXPECT_EQ(PotentiometerReader::normalizeRawValue(4095), 100);
        }

        TEST(PotentiometerReaderTest, ClampsOutOfRangeValues)
        {
            EXPECT_EQ(PotentiometerReader::normalizeRawValue(-10), 0);
            EXPECT_EQ(PotentiometerReader::normalizeRawValue(6000), 100);
        }

        TEST(PotentiometerReaderTest, DetectsOnlySignificantChanges)
        {
            EXPECT_FALSE(PotentiometerReader::hasSignificantChange(50, 51, 2));
            EXPECT_TRUE(PotentiometerReader::hasSignificantChange(50, 52, 2));
            EXPECT_TRUE(PotentiometerReader::hasSignificantChange(50, 48, 2));
        }

        TEST(PotentiometerReaderTest, BuildsJsonFriendlyEventPayload)
        {
            const PotentiometerEvent event = PotentiometerReader::createEvent(2780, 124532UL);

            EXPECT_STREQ(event.type, "POTENTIOMETER_CHANGE");
            EXPECT_EQ(event.rawValue, 2780);
            EXPECT_EQ(event.timestamp, 124532UL);
        }

    } // namespace
} // namespace inputs