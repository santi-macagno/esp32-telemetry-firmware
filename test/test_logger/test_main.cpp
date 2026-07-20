#include "utils/logger.hpp"
#include <gtest/gtest.h>

namespace utils
{
    namespace
    {
        TEST(LoggerTest, UniformityOfLogLevelTags)
        {
            // Validate that the level tags follow the standard format.
            EXPECT_STREQ(Logger::getLevelTag("INFO"), "INFO");
            EXPECT_STREQ(Logger::getLevelTag("WARNING"), "WARNING");
            EXPECT_STREQ(Logger::getLevelTag("ERROR"), "ERROR");
        }
    } // namespace
} // namespace utils