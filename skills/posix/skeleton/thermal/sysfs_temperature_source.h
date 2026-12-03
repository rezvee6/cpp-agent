// Licence header: replace with your project's header.
#ifndef THERMAL_SYSFS_TEMPERATURE_SOURCE_H
#define THERMAL_SYSFS_TEMPERATURE_SOURCE_H

#include "osal/file.h"
#include "thermal/temperature_source.h"
#include "vocabulary/result.h"

#include <array>
#include <cstddef>
#include <string_view>

namespace example::thermal
{

/// @brief Reads a temperature from a text file that holds one integer in millidegrees Celsius, as Linux hwmon does.
///
/// Thread safety: safe to call concurrently, provided the File implementation is.
class SysfsTemperatureSource final : public TemperatureSource
{
  public:
    static constexpr std::size_t kMaxPathLength{127U};

    /// @param file Used for every read. Must outlive the returned object.
    /// @param path File to read. Copied; need not outlive the call.
    /// @return The source, or kInvalidConfiguration if `path` is empty or longer than kMaxPathLength.
    static Result<SysfsTemperatureSource> Create(const osal::File& file, std::string_view path) noexcept;

    Result<MilliCelsius> Read() const noexcept override;

  private:
    SysfsTemperatureSource(const osal::File& file, std::string_view path) noexcept;

    /// Never null; a pointer instead of a reference so the class stays assignable.
    const osal::File* file_;
    /// Null-terminated copy of the path.
    std::array<char, kMaxPathLength + 1U> path_{};
};

}  // namespace example::thermal

#endif  // THERMAL_SYSFS_TEMPERATURE_SOURCE_H
