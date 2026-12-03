// Licence header: replace with your project's header.
#pragma once

#include <etl/expected.h>

#include <cstdint>

namespace voltage
{
enum class AnalogInputError : uint8_t
{
    NOT_READY,
    CONVERSION_FAILED
};

/**
 * One analog input channel, as the board support package provides it.
 *
 * \note Not ISR safe. Call from task context.
 */
class IAnalogInput
{
public:
    /// Returns the input voltage in millivolts, or the reason no value is available.
    virtual ::etl::expected<uint16_t, AnalogInputError> readMillivolts() = 0;

protected:
    // Never destroyed through this interface, so the destructor is neither public nor virtual.
    ~IAnalogInput() = default;
};

} // namespace voltage
