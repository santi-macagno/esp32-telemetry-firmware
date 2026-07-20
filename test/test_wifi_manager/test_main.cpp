#include "network/wifiManager.hpp"
#include <gtest/gtest.h>

namespace network
{
    namespace
    {
        constexpr unsigned long INTERVAL_MS = 5000UL;

        TEST(WifiManagerTest, DoesNotAttemptReconnectionIfAlreadyConnected)
        {
            WifiManager manager("SSID_TEST", "PASS_TEST", INTERVAL_MS);

            // While connected (true), it must never attempt to reconnect regardless of the time window.
            EXPECT_FALSE(manager.shouldAttemptReconnection(true, 1000UL));
            EXPECT_FALSE(manager.shouldAttemptReconnection(true, 10000UL));
        }

        TEST(WifiManagerTest, EvaluatesReconnectionIntervalsAccurately)
        {
            WifiManager manager("SSID_TEST", "PASS_TEST", INTERVAL_MS);
            unsigned long mockTime = 1000UL;

            // 1. First disconnection at 1000 ms: it must attempt to reconnect immediately.
            EXPECT_TRUE(manager.shouldAttemptReconnection(false, mockTime));

            // Simulate the manager starting the attempt and resetting its timer.
            manager.resetReconnectionTimer(mockTime);

            // 2. Advance to 4000 ms (only 3000 ms elapsed, below the 5 s interval).
            mockTime = 4000UL;
            EXPECT_FALSE(manager.shouldAttemptReconnection(false, mockTime));

            // 3. Advance exactly to the window edge (6000 ms -> exactly 5000 ms elapsed).
            mockTime = 6000UL;
            EXPECT_TRUE(manager.shouldAttemptReconnection(false, mockTime));
        }

        TEST(WifiManagerTest, FirstDisconnectionTriggersImmediateReconnect)
        {
            WifiManager manager("SSID_TEST", "PASS_TEST", INTERVAL_MS);

            EXPECT_TRUE(manager.shouldAttemptReconnection(false, 1000UL));
        }

        TEST(WifiManagerTest, ReconnectionIsBlockedBeforeIntervalExpires)
        {
            WifiManager manager("SSID_TEST", "PASS_TEST", INTERVAL_MS);

            manager.resetReconnectionTimer(1000UL);

            EXPECT_FALSE(manager.shouldAttemptReconnection(false, 2000UL));

            EXPECT_FALSE(manager.shouldAttemptReconnection(false, 3000UL));

            EXPECT_FALSE(manager.shouldAttemptReconnection(false, 5999UL));
        }

        TEST(WifiManagerTest, ReconnectionIsAllowedWhenIntervalExpires)
        {
            WifiManager manager("SSID_TEST", "PASS_TEST", INTERVAL_MS);

            manager.resetReconnectionTimer(1000UL);

            EXPECT_TRUE(manager.shouldAttemptReconnection(false, 6000UL));
        }

        TEST(WifiManagerTest, ConnectedStateNeverTriggersReconnect)
        {
            WifiManager manager("SSID_TEST", "PASS_TEST", INTERVAL_MS);

            EXPECT_FALSE(manager.shouldAttemptReconnection(true, 1000UL));

            EXPECT_FALSE(manager.shouldAttemptReconnection(true, 10000UL));

            EXPECT_FALSE(manager.shouldAttemptReconnection(true, 50000UL));
        }

        TEST(WifiManagerTest, ResetReconnectionTimerUpdatesReferenceTime)
        {
            WifiManager manager("SSID_TEST", "PASS_TEST", INTERVAL_MS);

            manager.resetReconnectionTimer(3000UL);

            EXPECT_FALSE(manager.shouldAttemptReconnection(false, 7000UL));

            EXPECT_TRUE(manager.shouldAttemptReconnection(false, 8000UL));
        }

    } // namespace
} // namespace network