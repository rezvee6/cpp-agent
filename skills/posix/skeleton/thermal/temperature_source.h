// Licence header: replace with your project's header.
#ifndef THERMAL_TEMPERATURE_SOURCE_H
#define THERMAL_TEMPERATURE_SOURCE_H

#include "vocabulary/result.h"

#include <cstdint>

namespace example::thermal
{

/// @brief A temperature in thousandths of a degree Celsius. A distinct type, so it cannot be mixed up with a raw count.
struct MilliCelsius final
{
    std::int32_t value;

    friend constexpr bool operator==(const MilliCelsius lhs, const MilliCelsius rhs) noexcept
    {
        return lhs.value == rhs.value;
    }

    friend constexpr bool operator<(const MilliCelsius lhs, const MilliCelsius rhs) noexcept
    {
        return lhs.value < rhs.value;
    }

    friend constexpr bool operator>=(const MilliCelsius lhs, const MilliCelsius rhs) noexcept
    {
        return !(lhs < rhs);
    }
};

/// @brief Something that can report the current temperature.
///
/// Thread safety: implementations state their own guarantee; assume none.
class TemperatureSource
{
  public:
    TemperatureSource() noexcept = default;
    virtual ~TemperatureSource() = default;

    /// @return The current temperature, or kSensorUnavailable / kMalformedReading.
    virtual Result<MilliCelsius> Read() const noexcept = 0;

  protected:
    TemperatureSource(const TemperatureSource&) = default;
    TemperatureSource& operator=(const TemperatureSource&) = default;
    TemperatureSource(TemperatureSource&&) noexcept = default;
    TemperatureSource& operator=(TemperatureSource&&) noexcept = default;
};

}  // namespace example::thermal

#endif  // THERMAL_TEMPERATURE_SOURCE_H
