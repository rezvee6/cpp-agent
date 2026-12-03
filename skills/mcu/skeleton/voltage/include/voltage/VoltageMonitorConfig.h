// Licence header: replace with your project's header.
#pragma once

#include <cstdint>

namespace voltage
{
/**
 * Configuration of a VoltageMonitor. Define it as a constant with static storage duration and
 * check it at compile time:
 *
 * \code
 * constexpr VoltageMonitorConfig CONFIG{9000U, 10000U, 3U, 5U, 10U};
 * static_assert(isValid(CONFIG), "invalid voltage monitor configuration");
 * \endcode
 */
struct VoltageMonitorConfig
{
    /// Below this filtered voltage the state becomes UNDERVOLTAGE.
    uint16_t undervoltageThresholdMv;
    /// At or above this filtered voltage the state returns to NORMAL. Greater than the threshold.
    uint16_t recoveryThresholdMv;
    /// Consecutive cycles a new state must persist before it is reported. At least 1.
    uint8_t debounceCycles;
    /// Consecutive failed readings before the state becomes SENSOR_FAULT. At least 1.
    uint8_t maxReadFailures;
    /// Time between two readings in milliseconds. At least 1.
    uint32_t cycleTimeMs;
};

constexpr bool isValid(VoltageMonitorConfig const& config)
{
    return (config.undervoltageThresholdMv < config.recoveryThresholdMv)
           && (config.debounceCycles >= 1U) && (config.maxReadFailures >= 1U)
           && (config.cycleTimeMs >= 1U);
}

} // namespace voltage
