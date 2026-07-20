#include "network/telemetry_client.hpp"
#include <gtest/gtest.h>
#include <string>

namespace network
{
    namespace
    {
        class MockTelemetryClient : public TelemetryClient
        {
        public:
            int simulatedHttpCode = 200;
            mutable int postCallCount = 0;
            mutable int delayCallCount = 0;

            explicit MockTelemetryClient(const app::AppConfig& config)
                : TelemetryClient(config)
            {
            }

        protected:
            int performPost(const std::string& url, const std::string& payload) const override
            {
                postCallCount++;
                return simulatedHttpCode;
            }

            void delayMs(unsigned long ms) const override
            {
                delayCallCount++;
            }
        };

        app::AppConfig dummyConfig = {"", "", "http://mock-backend", "", 0, 0, 0, 0, 0, 0, 0, 0};

        TEST(TelemetryClientTest, SuccessfulPostDoesNotRetry)
        {
            MockTelemetryClient client(dummyConfig);
            client.simulatedHttpCode = 201;

            domain::JoystickEvent event = domain::JoystickEvent::create(0.5f, 0.5f, "UP_RIGHT", 100);
            bool result = client.sendEvent(event);

            EXPECT_TRUE(result);
            EXPECT_EQ(client.postCallCount, 1);
            EXPECT_EQ(client.delayCallCount, 0);
        }

        TEST(TelemetryClientTest, RetriesOnTimeoutAndEventuallyFails)
        {
            MockTelemetryClient client(dummyConfig);
            client.simulatedHttpCode = -1;

            domain::JoystickEvent event = domain::JoystickEvent::create(0.0f, 0.0f, "CENTER", 100);
            bool result = client.sendEvent(event);

            EXPECT_FALSE(result);
            EXPECT_EQ(client.postCallCount, 3);
            EXPECT_EQ(client.delayCallCount, 2);
        }

        TEST(TelemetryClientTest, DoesNotRetryOnClientError)
        {
            MockTelemetryClient client(dummyConfig);
            client.simulatedHttpCode = 400;

            domain::JoystickEvent event = domain::JoystickEvent::create(0.0f, 0.0f, "CENTER", 100);
            bool result = client.sendEvent(event);

            EXPECT_FALSE(result);
            EXPECT_EQ(client.postCallCount, 1);
        }
    } // namespace
} // namespace network