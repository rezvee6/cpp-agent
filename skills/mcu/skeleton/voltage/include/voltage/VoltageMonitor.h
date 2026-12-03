// Licence header: replace with your project's header.
#pragma once

#include "voltage/IAnalogInput.h"
#include "voltage/IVoltageListener.h"
#include "voltage/VoltageMonitorConfig.h"
#include "voltage/VoltageState.h"

#include <async/Async.h>
#include <etl/array.h>
#include <lifecycle/AsyncLifecycleComponent.h>

#include <cstddef>
#include <cstdint>

namespace voltage
{
/**
 * Samples an analog input at a fixed rate, filters it and reports undervoltage and sensor faults.
 *
 * The state changes only after it has persisted for the configured number of cycles, and leaves
 * UNDERVOLTAGE only once the voltage is back above the recovery threshold.
 *
 * \note Runs entirely on the context passed to the constructor. Not ISR safe. All collaborators
 *       and the configuration must outlive this object.
 */
class VoltageMonitor final
: public ::lifecycle::AsyncLifecycleComponent
, private ::async::IRunnable
{
public:
    /// Number of readings in the moving average.
    static constexpr size_t FILTER_LENGTH = 4U;

    VoltageMonitor(
        ::async::ContextType context,
        IAnalogInput& input,
        IVoltageListener& listener,
        VoltageMonitorConfig const& config);

    VoltageMonitor(VoltageMonitor const&)            = delete;
    VoltageMonitor& operator=(VoltageMonitor const&) = delete;

    VoltageState getState() const;

private:
    void init() override;
    void run() override;
    void shutdown() override;

    void execute() override;

    void handleReading(uint16_t millivolts);
    void handleReadFailure();
    uint16_t average() const;
    VoltageState targetState(uint16_t averageMv) const;
    void setState(VoltageState state);
    void clearFilter();

    ::async::ContextType const _context;
    IAnalogInput& _input;
    IVoltageListener& _listener;
    VoltageMonitorConfig const& _config;
    ::async::TimeoutType _timeout;
    ::etl::array<uint16_t, FILTER_LENGTH> _samples;
    size_t _sampleCount;
    size_t _nextSample;
    uint8_t _debounceCounter;
    uint8_t _readFailures;
    VoltageState _state;
};

} // namespace voltage
