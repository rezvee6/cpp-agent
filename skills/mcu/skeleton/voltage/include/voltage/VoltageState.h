// Licence header: replace with your project's header.
#pragma once

#include <cstdint>

namespace voltage
{
enum class VoltageState : uint8_t
{
    NORMAL,
    UNDERVOLTAGE,
    SENSOR_FAULT
};

} // namespace voltage
