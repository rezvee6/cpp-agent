// Licence header: replace with your project's header.
#ifndef THERMAL_ALARM_SINK_H
#define THERMAL_ALARM_SINK_H

#include <cstdint>

namespace example::thermal
{

enum class ThermalState : std::uint8_t
{
    kNormal = 0,
    kWarning = 1,
    kCritical = 2,
};

/// @brief Receives a notification each time the thermal state changes.
class AlarmSink
{
  public:
    AlarmSink() noexcept = default;
    virtual ~AlarmSink() = default;

    /// @brief Called once per state change, on the thread that called ThermalMonitor::Poll(). Must not block.
    virtual void OnStateChanged(ThermalState state) noexcept = 0;

  protected:
    AlarmSink(const AlarmSink&) = default;
    AlarmSink& operator=(const AlarmSink&) = default;
    AlarmSink(AlarmSink&&) noexcept = default;
    AlarmSink& operator=(AlarmSink&&) noexcept = default;
};

}  // namespace example::thermal

#endif  // THERMAL_ALARM_SINK_H
