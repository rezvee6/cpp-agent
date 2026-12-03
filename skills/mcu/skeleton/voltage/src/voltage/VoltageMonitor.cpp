// Licence header: replace with your project's header.
#include "voltage/VoltageMonitor.h"

#include "voltage/Logger.h"

#include <etl/error_handler.h>

namespace voltage
{
using ::util::logger::Logger;

VoltageMonitor::VoltageMonitor(
    ::async::ContextType const context,
    IAnalogInput& input,
    IVoltageListener& listener,
    VoltageMonitorConfig const& config)
: _context(context)
, _input(input)
, _listener(listener)
, _config(config)
, _timeout()
, _samples()
, _sampleCount(0U)
, _nextSample(0U)
, _debounceCounter(0U)
, _readFailures(0U)
, _state(VoltageState::NORMAL)
{
    setTransitionContext(context);
}

VoltageState VoltageMonitor::getState() const { return _state; }

void VoltageMonitor::init()
{
    // A configuration that fails this check is a programming error, not a runtime condition.
    ETL_ASSERT(isValid(_config), ETL_ERROR_GENERIC("invalid voltage monitor configuration"));

    clearFilter();
    _debounceCounter = 0U;
    _readFailures    = 0U;
    _state           = VoltageState::NORMAL;
    transitionDone();
}

void VoltageMonitor::run()
{
    ::async::scheduleAtFixedRate(
        _context,
        *this,
        _timeout,
        _config.cycleTimeMs,
        ::async::TimeUnit::MILLISECONDS);
    transitionDone();
}

void VoltageMonitor::shutdown()
{
    _timeout.cancel();
    transitionDone();
}

void VoltageMonitor::execute()
{
    auto const reading = _input.readMillivolts();
    if (reading.has_value())
    {
        handleReading(reading.value());
    }
    else
    {
        handleReadFailure();
    }
}

void VoltageMonitor::handleReading(uint16_t const millivolts)
{
    _readFailures         = 0U;
    _samples[_nextSample] = millivolts;
    _nextSample           = (_nextSample + 1U) % FILTER_LENGTH;
    if (_sampleCount < FILTER_LENGTH)
    {
        ++_sampleCount;
    }
    if (_sampleCount < FILTER_LENGTH)
    {
        // Not enough readings for a meaningful average yet.
        return;
    }

    VoltageState const target = targetState(average());
    if (target == _state)
    {
        _debounceCounter = 0U;
        return;
    }
    ++_debounceCounter;
    if (_debounceCounter >= _config.debounceCycles)
    {
        setState(target);
    }
}

void VoltageMonitor::handleReadFailure()
{
    if (_state == VoltageState::SENSOR_FAULT)
    {
        return;
    }
    ++_readFailures;
    if (_readFailures >= _config.maxReadFailures)
    {
        // Logged once, on the transition, not on every failed cycle.
        Logger::error(
            VOLTAGE,
            "analog input failed %u times in a row",
            static_cast<unsigned int>(_readFailures));
        clearFilter();
        setState(VoltageState::SENSOR_FAULT);
    }
}

uint16_t VoltageMonitor::average() const
{
    uint32_t sum = 0U;
    for (uint16_t const sample : _samples)
    {
        sum += sample;
    }
    return static_cast<uint16_t>(sum / FILTER_LENGTH);
}

VoltageState VoltageMonitor::targetState(uint16_t const averageMv) const
{
    if (_state == VoltageState::UNDERVOLTAGE)
    {
        return (averageMv >= _config.recoveryThresholdMv) ? VoltageState::NORMAL
                                                          : VoltageState::UNDERVOLTAGE;
    }
    return (averageMv < _config.undervoltageThresholdMv) ? VoltageState::UNDERVOLTAGE
                                                         : VoltageState::NORMAL;
}

void VoltageMonitor::setState(VoltageState const state)
{
    _debounceCounter = 0U;
    _state           = state;
    _listener.voltageStateChanged(state);
}

void VoltageMonitor::clearFilter()
{
    _samples.fill(0U);
    _sampleCount = 0U;
    _nextSample  = 0U;
}

} // namespace voltage
