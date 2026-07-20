#include <Arduino.h>

#include "appConfig.hpp"
#include "inputs/buttons.hpp"
#include "inputs/joystick.hpp"
#include "inputs/potentiometer.hpp"
#include "network/networkClient.hpp"
#include "network/telemetry_client.hpp"
#include "utils/logger.hpp"

auto constexpr SERIAL_BAUD_RATE = 115200;
auto constexpr DELAY_BETWEEN_TASKS_MS = 100;

namespace
{
    network::NetworkClient networkClient(app::CONFIG);
    network::TelemetryClient telemetryClient(app::CONFIG);
    inputs::PotentiometerReader potentiometerReader(app::CONFIG.potentiometerPin, app::CONFIG.potentiometerThreshold);
    inputs::JoystickReader joystickReader(app::CONFIG.joystickXPin,
                                          app::CONFIG.joystickYPin,
                                          app::CONFIG.joystickDeadZone,
                                          app::CONFIG.joystickMoveThreshold);
    inputs::ButtonReader buttonReader(app::CONFIG.buttonAPin,
                                      app::CONFIG.buttonBPin,
                                      app::CONFIG.buttonCPin,
                                      app::CONFIG.buttonDebounceIntervalMs);
    unsigned long lastLedPollAt = 0;
    network::LedState currentLedState {false, false};

    void applyLedState(const network::LedState& ledState)
    {
        digitalWrite(app::CONFIG.ledPin, ledState.enabled ? HIGH : LOW);
    }

    void handleLedPollingTask()
    {
        if (millis() - lastLedPollAt < app::CONFIG.ledPollIntervalMs)
        {
            return;
        }

        lastLedPollAt = millis();
        networkClient.ensureWifiConnection();

        if (!networkClient.isConnected())
        {
            utils::Logger::warning("Skipping LED polling because Wi-Fi is offline.");
            return;
        }

        const network::LedState nextState = networkClient.fetchLedState();
        if (!nextState.known)
        {
            return;
        }

        if (!currentLedState.known || currentLedState.enabled != nextState.enabled)
        {
            applyLedState(nextState);
            utils::Logger::info(String("LED changed to ") + (nextState.enabled ? "ON" : "OFF"));
        }

        currentLedState = nextState;
    }

    void handlePotentiometerTask()
    {
        inputs::PotentiometerEvent event {};

        if (!potentiometerReader.poll(event))
        {
            return;
        }

        domain::PotentiometerEvent domainEvent = domain::PotentiometerEvent::create(event.rawValue, event.timestamp);

        if (!domainEvent.isValid)
            return;

        networkClient.ensureWifiConnection();

        if (!networkClient.isConnected())
        {
            utils::Logger::warning("Skipping potentiometer event because Wi-Fi is offline.");
            return;
        }

        telemetryClient.sendEvent(domainEvent);
    }

    void handleJoystickTask()
    {
        inputs::JoystickEvent event {};
        if (!joystickReader.poll(event))
        {
            return;
        }

        utils::Logger::info(String("Joystick event type=") + event.type + " x=" + String(event.x, 2) +
                            " y=" + String(event.y, 2) + " dir=" + event.direction + " ts=" + String(event.timestamp));

        domain::JoystickEvent domainEvent =
            domain::JoystickEvent::create(event.x, event.y, event.direction, event.timestamp);

        if (!domainEvent.isValid)
        {
            return;
        }
        networkClient.ensureWifiConnection();

        if (!networkClient.isConnected())
        {
            utils::Logger::warning("Skipping joystick event because Wi-Fi is offline.");
            return;
        }

        telemetryClient.sendEvent(domainEvent);
    }

    void handleButtonsTask()
    {
        inputs::ButtonEvent event {};
        if (!buttonReader.poll(event))
        {
            return;
        }

        bool isPressed = (event.action == inputs::ButtonAction::PRESSED);
        const char* actionStr = isPressed ? "PRESSED" : "RELEASED";

        utils::Logger::info(String("Button event name=") + event.buttonName + " action=" + actionStr);

        // Map the button name to a numeric domain ID.
        uint8_t btnId = 0;
        if (String(event.buttonName) == "BUTTON_A")
            btnId = 1;
        else if (String(event.buttonName) == "BUTTON_B")
            btnId = 2;
        else if (String(event.buttonName) == "BUTTON_C")
            btnId = 3;

        // Transform the hardware reading into a domain event.
        domain::ButtonEvent domainEvent = domain::ButtonEvent::create(btnId, isPressed, event.timestamp);

        if (!domainEvent.isValid)
            return;

        networkClient.ensureWifiConnection();
        if (!networkClient.isConnected())
            return;

        telemetryClient.sendEvent(domainEvent);
    }
} // namespace

void setup()
{
    Serial.begin(SERIAL_BAUD_RATE);
    pinMode(app::CONFIG.ledPin, OUTPUT);
    digitalWrite(app::CONFIG.ledPin, LOW);

    delay(DELAY_BETWEEN_TASKS_MS * 10); // Allow time for the serial monitor to connect before printing logs.
    utils::Logger::info("Firmware started. Booting...");

    potentiometerReader.begin();
    networkClient.begin();
    buttonReader.begin();
    joystickReader.begin();

    utils::Logger::info("All peripherals initialized successfully");
}

void loop()
{
    handleLedPollingTask();
    handlePotentiometerTask();
    handleJoystickTask();
    handleButtonsTask();

    delay(DELAY_BETWEEN_TASKS_MS);
}
