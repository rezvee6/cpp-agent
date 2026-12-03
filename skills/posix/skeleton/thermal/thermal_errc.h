// Licence header: replace with your project's header.
#ifndef THERMAL_THERMAL_ERRC_H
#define THERMAL_THERMAL_ERRC_H

#include "vocabulary/result.h"

#include <string_view>

namespace example::thermal
{

/// @brief Every recoverable failure this module can report.
enum class ThermalErrc : ErrorCode
{
    kInvalidConfiguration = 1,
    kSensorUnavailable = 2,
    kMalformedReading = 3,
};

Error MakeError(ThermalErrc code, std::string_view user_message = {}) noexcept;

}  // namespace example::thermal

#endif  // THERMAL_THERMAL_ERRC_H
