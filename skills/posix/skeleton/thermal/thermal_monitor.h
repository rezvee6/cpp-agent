// Licence header: replace with your project's header.
#ifndef THERMAL_THERMAL_MONITOR_H
#define THERMAL_THERMAL_MONITOR_H

#include "thermal/alarm_sink.h"
#include "thermal/temperature_source.h"
#include "vocabulary/result.h"

namespace example::thermal
{

struct ThermalConfig final
{
    /// At or above this temperature the state is at least kWarning.
    MilliCelsius warning_threshold;
    /// At or above this temperature the state is kCritical. Must be greater than warning_threshold.
    MilliCelsius critical_threshold;
    /// The state drops back only once the temperature is more than this far below the threshold. Must not be negative.
    MilliCelsius hysteresis;
};

/// @brief Classifies the temperature as normal, warning or critical and reports every change of state.
///
/// Thread safety: not thread safe. Create the object and call Poll() from one thread.
class ThermalMonitor final
{
  public:
    /// @param source Read on every Poll(). Must outlive the returned object.
    /// @param sink Notified on every state change. Must outlive the returned object.
    /// @return The monitor in state kNormal, or kInvalidConfiguration if `config` violates its documented limits.
    static Result<ThermalMonitor> Create(const TemperatureSource& source,
                                         AlarmSink& sink,
                                         const ThermalConfig& config) noexcept;

    /// @brief Reads the temperature once and updates the state.
    /// @return The state after this reading. If the source fails, its error is returned, the state is unchanged
    ///         and the sink is not called.
    Result<ThermalState> Poll() noexcept;

    ThermalState State() const noexcept;

  private:
    ThermalMonitor(const TemperatureSource& source, AlarmSink& sink, const ThermalConfig& config) noexcept;

    ThermalState NextState(MilliCelsius temperature) const noexcept;

    /// Never null.
    const TemperatureSource* source_;
    /// Never null.
    AlarmSink* sink_;
    ThermalConfig config_;
    ThermalState state_{ThermalState::kNormal};
};

}  // namespace example::thermal

#endif  // THERMAL_THERMAL_MONITOR_H
