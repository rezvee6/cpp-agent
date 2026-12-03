// Licence header: replace with your project's header.
#include "thermal/thermal_monitor.h"

#include "thermal/thermal_errc.h"

#include <cstdint>

namespace example::thermal
{
namespace
{

// Limits on configuration values. They also guarantee that threshold minus hysteresis cannot overflow.
constexpr MilliCelsius kMinThreshold{-273150};
constexpr MilliCelsius kMaxThreshold{1000000};
constexpr MilliCelsius kMaxHysteresis{100000};

constexpr MilliCelsius Below(const MilliCelsius threshold, const MilliCelsius margin) noexcept
{
    return MilliCelsius{threshold.value - margin.value};
}

bool IsValid(const ThermalConfig& config) noexcept
{
    const bool thresholds_in_range{(config.warning_threshold >= kMinThreshold) &&
                                   (config.critical_threshold < kMaxThreshold)};
    const bool thresholds_ordered{config.warning_threshold < config.critical_threshold};
    const bool hysteresis_in_range{(config.hysteresis >= MilliCelsius{0}) && (config.hysteresis < kMaxHysteresis)};
    return thresholds_in_range && thresholds_ordered && hysteresis_in_range;
}

}  // namespace

Result<ThermalMonitor> ThermalMonitor::Create(const TemperatureSource& source,
                                              AlarmSink& sink,
                                              const ThermalConfig& config) noexcept
{
    if (!IsValid(config))
    {
        return MakeUnexpected(ThermalErrc::kInvalidConfiguration);
    }
    return ThermalMonitor{source, sink, config};
}

ThermalMonitor::ThermalMonitor(const TemperatureSource& source, AlarmSink& sink, const ThermalConfig& config) noexcept
    : source_{&source}, sink_{&sink}, config_{config}
{
}

Result<ThermalState> ThermalMonitor::Poll() noexcept
{
    const auto temperature = source_->Read();
    if (!temperature.has_value())
    {
        // The source has already logged the cause. Forward the error without logging it again.
        return Unexpected<Error>{temperature.error()};
    }

    const ThermalState next{NextState(temperature.value())};
    if (next != state_)
    {
        state_ = next;
        sink_->OnStateChanged(state_);
    }
    return state_;
}

ThermalState ThermalMonitor::State() const noexcept
{
    return state_;
}

ThermalState ThermalMonitor::NextState(const MilliCelsius temperature) const noexcept
{
    if (temperature >= config_.critical_threshold)
    {
        return ThermalState::kCritical;
    }
    const bool holding_critical{(state_ == ThermalState::kCritical) &&
                                (temperature >= Below(config_.critical_threshold, config_.hysteresis))};
    if (holding_critical)
    {
        return ThermalState::kCritical;
    }
    if (temperature >= config_.warning_threshold)
    {
        return ThermalState::kWarning;
    }
    const bool holding_warning{(state_ != ThermalState::kNormal) &&
                               (temperature >= Below(config_.warning_threshold, config_.hysteresis))};
    return holding_warning ? ThermalState::kWarning : ThermalState::kNormal;
}

}  // namespace example::thermal
