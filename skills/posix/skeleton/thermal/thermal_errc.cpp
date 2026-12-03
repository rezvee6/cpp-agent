// Licence header: replace with your project's header.
#include "thermal/thermal_errc.h"

namespace example::thermal
{
namespace
{

class ThermalErrorDomain final : public ErrorDomain
{
  public:
    std::string_view MessageFor(const ErrorCode code) const noexcept override
    {
        switch (static_cast<ThermalErrc>(code))
        {
            case ThermalErrc::kInvalidConfiguration:
                return "invalid thermal configuration";
            case ThermalErrc::kSensorUnavailable:
                return "temperature sensor unavailable";
            case ThermalErrc::kMalformedReading:
                return "malformed temperature reading";
            default:
                return "unknown thermal error";
        }
    }
};

constexpr ThermalErrorDomain kThermalErrorDomain{};

}  // namespace

Error MakeError(const ThermalErrc code, const std::string_view user_message) noexcept
{
    return Error{static_cast<ErrorCode>(code), kThermalErrorDomain, user_message};
}

}  // namespace example::thermal
