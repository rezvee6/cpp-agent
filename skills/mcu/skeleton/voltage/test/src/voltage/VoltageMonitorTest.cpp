// Licence header: replace with your project's header.
#include "voltage/VoltageMonitor.h"

#include "voltage/AnalogInputMock.h"
#include "voltage/VoltageListenerMock.h"

#include <async/HostScheduler.h>
#include <lifecycle/LifecycleComponentCallbackMock.h>
#include <util/logger/Logger.h>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace
{
using namespace ::testing;
using ::lifecycle::ILifecycleComponent;
using ::util::logger::Level;
using ::voltage::AnalogInputError;
using ::voltage::VoltageMonitor;
using ::voltage::VoltageMonitorConfig;
using ::voltage::VoltageState;

using Transition = ILifecycleComponent::Transition::Type;
using Reading    = ::etl::expected<uint16_t, AnalogInputError>;

constexpr VoltageMonitorConfig CONFIG{9000U, 10000U, 3U, 5U, 10U};
static_assert(::voltage::isValid(CONFIG), "invalid voltage monitor configuration");

constexpr VoltageMonitorConfig INVALID_CONFIG{10000U, 9000U, 3U, 5U, 10U};
static_assert(!::voltage::isValid(INVALID_CONFIG), "configuration should be rejected");

constexpr ::async::ContextType CONTEXT = 1U;

constexpr uint16_t NOMINAL_MV            = 12000U;
constexpr uint16_t LOW_MV                = 8000U;
constexpr uint16_t BETWEEN_THRESHOLDS_MV = 9500U;

constexpr uint32_t ONE_CYCLE_MS = 10U;
// The filter needs four readings; the state then has to persist for three cycles.
constexpr uint32_t UNTIL_FILTER_FULL_MS       = 40U;
constexpr uint32_t ONE_CYCLE_BEFORE_REPORT_MS = 50U;
constexpr uint32_t UNTIL_STATE_REPORTED_MS    = 60U;
constexpr uint32_t UNTIL_FAULT_REPORTED_MS    = 50U;
constexpr uint32_t LONG_TIME_MS               = 1000U;

class VoltageMonitorTest : public Test
{
protected:
    void SetUp() override
    {
        ::async::host::reset();
        ::util::logger::host::reset();
        _monitor.initCallback(_callback);
    }

    void startMonitor()
    {
        _monitor.startTransition(Transition::INIT);
        _monitor.startTransition(Transition::RUN);
    }

    void givenReading(Reading const& reading)
    {
        EXPECT_CALL(_input, readMillivolts()).WillRepeatedly(Return(reading));
    }

    StrictMock<::voltage::AnalogInputMock> _input;
    StrictMock<::voltage::VoltageListenerMock> _listener;
    NiceMock<::lifecycle::LifecycleComponentCallbackMock> _callback;
    VoltageMonitor _monitor{CONTEXT, _input, _listener, CONFIG};
};

/**
 * Test that each transition is reported as done.
 *
 * The lifecycle manager waits for this report before it continues, so a component that
 * forgets it blocks start-up or shutdown of the whole system.
 */
TEST_F(VoltageMonitorTest, ReportsEveryTransitionAsDone)
{
    StrictMock<::lifecycle::LifecycleComponentCallbackMock> callback;
    _monitor.initCallback(callback);
    EXPECT_CALL(callback, transitionDone(Ref(_monitor))).Times(3);

    _monitor.startTransition(Transition::INIT);
    _monitor.startTransition(Transition::RUN);
    _monitor.startTransition(Transition::SHUTDOWN);
}

/**
 * Test that the input is not read before the RUN transition.
 */
TEST_F(VoltageMonitorTest, DoesNotSampleBeforeRun)
{
    _monitor.startTransition(Transition::INIT);

    ::async::host::advance(LONG_TIME_MS);
}

/**
 * Test that the input is read once per configured cycle while running.
 */
TEST_F(VoltageMonitorTest, SamplesOncePerCycle)
{
    EXPECT_CALL(_input, readMillivolts()).Times(3).WillRepeatedly(Return(Reading(NOMINAL_MV)));
    startMonitor();

    ::async::host::advance(3U * ONE_CYCLE_MS);
}

/**
 * Test that the input is no longer read after the SHUTDOWN transition.
 */
TEST_F(VoltageMonitorTest, StopsSamplingAfterShutdown)
{
    EXPECT_CALL(_input, readMillivolts()).Times(1).WillRepeatedly(Return(Reading(NOMINAL_MV)));
    startMonitor();
    ::async::host::advance(ONE_CYCLE_MS);

    _monitor.startTransition(Transition::SHUTDOWN);
    ::async::host::advance(LONG_TIME_MS);
}

/**
 * Test that a nominal voltage is never reported to the listener.
 *
 * The state starts as NORMAL and only changes are reported.
 */
TEST_F(VoltageMonitorTest, StaysNormalAtNominalVoltage)
{
    givenReading(Reading(NOMINAL_MV));
    startMonitor();

    ::async::host::advance(LONG_TIME_MS);

    EXPECT_EQ(VoltageState::NORMAL, _monitor.getState());
}

/**
 * Test that undervoltage is not reported before the debounce time has passed.
 *
 * One cycle before the debounce time ends the listener must not have been called.
 */
TEST_F(VoltageMonitorTest, DoesNotReportUndervoltageBeforeDebounceExpires)
{
    givenReading(Reading(LOW_MV));
    startMonitor();

    ::async::host::advance(ONE_CYCLE_BEFORE_REPORT_MS);

    EXPECT_EQ(VoltageState::NORMAL, _monitor.getState());
}

/**
 * Test that undervoltage is reported exactly once after the debounce time.
 *
 * The voltage stays low for much longer than the debounce time; the listener must still be
 * called only once.
 */
TEST_F(VoltageMonitorTest, ReportsUndervoltageOnceAfterDebounce)
{
    givenReading(Reading(LOW_MV));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::UNDERVOLTAGE)).Times(1);
    startMonitor();

    ::async::host::advance(LONG_TIME_MS);

    EXPECT_EQ(VoltageState::UNDERVOLTAGE, _monitor.getState());
}

/**
 * Test that the state stays UNDERVOLTAGE while the voltage is between the two thresholds.
 *
 * The voltage rises above the undervoltage threshold but not above the recovery threshold.
 */
TEST_F(VoltageMonitorTest, StaysInUndervoltageBelowRecoveryThreshold)
{
    givenReading(Reading(LOW_MV));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::UNDERVOLTAGE)).Times(1);
    startMonitor();
    ::async::host::advance(UNTIL_STATE_REPORTED_MS);

    givenReading(Reading(BETWEEN_THRESHOLDS_MV));
    ::async::host::advance(LONG_TIME_MS);

    EXPECT_EQ(VoltageState::UNDERVOLTAGE, _monitor.getState());
}

/**
 * Test that the state returns to NORMAL once the voltage is above the recovery threshold.
 */
TEST_F(VoltageMonitorTest, ReturnsToNormalAboveRecoveryThreshold)
{
    givenReading(Reading(LOW_MV));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::UNDERVOLTAGE)).Times(1);
    startMonitor();
    ::async::host::advance(UNTIL_STATE_REPORTED_MS);

    givenReading(Reading(NOMINAL_MV));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::NORMAL)).Times(1);
    ::async::host::advance(LONG_TIME_MS);

    EXPECT_EQ(VoltageState::NORMAL, _monitor.getState());
}

/**
 * Test that a sensor fault is reported after the configured number of failed readings.
 */
TEST_F(VoltageMonitorTest, ReportsSensorFaultAfterRepeatedReadFailures)
{
    givenReading(Reading(::etl::unexpected<AnalogInputError>(AnalogInputError::NOT_READY)));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::SENSOR_FAULT)).Times(1);
    startMonitor();

    ::async::host::advance(UNTIL_FAULT_REPORTED_MS);

    EXPECT_EQ(VoltageState::SENSOR_FAULT, _monitor.getState());
}

/**
 * Test that a persistent sensor fault is logged only once.
 *
 * The input keeps failing for a long time. The error must be logged when the state changes,
 * not on every cycle.
 */
TEST_F(VoltageMonitorTest, LogsPersistentSensorFaultOnce)
{
    givenReading(Reading(::etl::unexpected<AnalogInputError>(AnalogInputError::NOT_READY)));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::SENSOR_FAULT)).Times(1);
    startMonitor();

    ::async::host::advance(LONG_TIME_MS);

    EXPECT_EQ(1U, ::util::logger::host::count(Level::ERROR));
}

/**
 * Test that the monitor leaves SENSOR_FAULT when readings are available again.
 *
 * After the fault the filter starts empty, so the new state is reported only after the filter
 * is full and the debounce time has passed.
 */
TEST_F(VoltageMonitorTest, RecoversFromSensorFaultWhenReadingsReturn)
{
    givenReading(Reading(::etl::unexpected<AnalogInputError>(AnalogInputError::NOT_READY)));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::SENSOR_FAULT)).Times(1);
    startMonitor();
    ::async::host::advance(UNTIL_FAULT_REPORTED_MS);

    givenReading(Reading(NOMINAL_MV));
    EXPECT_CALL(_listener, voltageStateChanged(VoltageState::NORMAL)).Times(1);
    ::async::host::advance(UNTIL_STATE_REPORTED_MS);

    EXPECT_EQ(VoltageState::NORMAL, _monitor.getState());
}

/**
 * Test that the filter delays evaluation until it holds enough readings.
 *
 * With a low voltage from the start, the state must still be NORMAL when the filter has just
 * become full, because the debounce time has not started to count before that.
 */
TEST_F(VoltageMonitorTest, DoesNotEvaluateBeforeFilterIsFull)
{
    givenReading(Reading(LOW_MV));
    startMonitor();

    ::async::host::advance(UNTIL_FILTER_FULL_MS);

    EXPECT_EQ(VoltageState::NORMAL, _monitor.getState());
}

using VoltageMonitorDeathTest = VoltageMonitorTest;

/**
 * Test that an invalid configuration is treated as a programming error.
 *
 * The INIT transition must stop the program through the assert handler.
 */
TEST_F(VoltageMonitorDeathTest, AssertsOnInvalidConfiguration)
{
    VoltageMonitor monitor{CONTEXT, _input, _listener, INVALID_CONFIG};

    EXPECT_DEATH(
        monitor.startTransition(Transition::INIT),
        "invalid voltage monitor configuration");
}

} // namespace
