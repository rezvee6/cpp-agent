// Licence header: replace with your project's header.
#include "thermal/sysfs_temperature_source.h"

#include "thermal/thermal_errc.h"
#include "vocabulary/log.h"
#include "vocabulary/span.h"

#include <charconv>
#include <cstdint>
#include <system_error>

namespace example::thermal
{
namespace
{

constexpr std::size_t kMaxReadingLength{32U};
constexpr std::int32_t kAbsoluteZero{-273150};
constexpr std::int32_t kMaxPlausible{1000000};

// The file content comes from outside the process, so every property is checked before use.
Result<MilliCelsius> Parse(std::string_view text) noexcept
{
    while (!text.empty() && ((text.back() == '\n') || (text.back() == ' ')))
    {
        text.remove_suffix(1U);
    }
    if (text.empty())
    {
        return MakeUnexpected(ThermalErrc::kMalformedReading, "empty reading");
    }

    std::int32_t value{0};
    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic): from_chars takes a pointer range; in bounds
    const char* const end{text.data() + text.size()};
    const auto conversion = std::from_chars(text.data(), end, value);
    if ((conversion.ec != std::errc{}) || (conversion.ptr != end))
    {
        return MakeUnexpected(ThermalErrc::kMalformedReading, "not an integer");
    }
    if ((value < kAbsoluteZero) || (value > kMaxPlausible))
    {
        return MakeUnexpected(ThermalErrc::kMalformedReading, "out of range");
    }
    return MilliCelsius{value};
}

}  // namespace

Result<SysfsTemperatureSource> SysfsTemperatureSource::Create(const osal::File& file,
                                                              const std::string_view path) noexcept
{
    if (path.empty() || (path.size() > kMaxPathLength))
    {
        return MakeUnexpected(ThermalErrc::kInvalidConfiguration, "path empty or too long");
    }
    return SysfsTemperatureSource{file, path};
}

SysfsTemperatureSource::SysfsTemperatureSource(const osal::File& file, const std::string_view path) noexcept
    : file_{&file}
{
    // Create() has checked the length, so the copy leaves the terminating null in place.
    static_cast<void>(path.copy(path_.data(), kMaxPathLength));
}

Result<MilliCelsius> SysfsTemperatureSource::Read() const noexcept
{
    std::array<char, kMaxReadingLength> text{};
    const auto bytes_read = file_->Read(path_.data(), Span<char>{text});
    if (!bytes_read.has_value())
    {
        // Logged here, once: this is where the failure becomes an error for our caller.
        log::LogError() << "Cannot read temperature from " << std::string_view{path_.data()} << ": "
                        << bytes_read.error().Message();
        return MakeUnexpected(ThermalErrc::kSensorUnavailable);
    }
    if (bytes_read.value() > text.size())
    {
        return MakeUnexpected(ThermalErrc::kMalformedReading, "length exceeds buffer");
    }
    return Parse(std::string_view{text.data(), bytes_read.value()});
}

}  // namespace example::thermal
