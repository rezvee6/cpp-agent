// Licence header: replace with your project's header.
#include "thermal/thermal_monitor.h"

#include "thermal/alarm_sink_mock.h"
#include "thermal/temperature_source_mock.h"
#include "thermal/thermal_errc.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace example::thermal
{
namespace
{

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;

constexpr ThermalConfig kConfig{MilliCelsius{80000}, MilliCelsius{95000}, MilliCelsius{5000}};
constexpr MilliCelsius kCool{40000};
constexpr MilliCelsius kWarm{85000};
constexpr MilliCelsius kJustBelowWarning{77000};
constexpr MilliCelsius kWellBelowWarning{74000};
constexpr MilliCelsius kHot{96000};

TEST(ThermalMonitorCreateTest, RejectsWarningThresholdAtOrAboveCriticalThreshold)
{
    // Given a configuration whose thresholds are in the wrong order
    NiceMock<TemperatureSourceMock> source{};
    NiceMock<AlarmSinkMock> sink{};
    const ThermalConfig config{MilliCelsius{95000}, MilliCelsius{95000}, MilliCelsius{5000}};

    // When creating a monitor
    const auto result = ThermalMonitor::Create(source, sink, config);

    // Then creation fails with kInvalidConfiguration
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kInvalidConfiguration);
}

TEST(ThermalMonitorCreateTest, RejectsNegativeHysteresis)
{
    // Given a configuration with a negative hysteresis
    NiceMock<TemperatureSourceMock> source{};
    NiceMock<AlarmSinkMock> sink{};
    const ThermalConfig config{MilliCelsius{80000}, MilliCelsius{95000}, MilliCelsius{-1}};

    // When creating a monitor
    const auto result = ThermalMonitor::Create(source, sink, config);

    // Then creation fails with kInvalidConfiguration
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kInvalidConfiguration);
}

class ThermalMonitorFixture : public ::testing::Test
{
  protected:
    void GivenTemperature(const MilliCelsius temperature)
    {
        ON_CALL(source_, Read()).WillByDefault(Return(Result<MilliCelsius>{temperature}));
    }

    NiceMock<TemperatureSourceMock> source_{};
    NiceMock<AlarmSinkMock> sink_{};
    ThermalMonitor unit_{ThermalMonitor::Create(source_, sink_, kConfig).value()};
};

TEST_F(ThermalMonitorFixture, PollReportsNormalBelowWarningThreshold)
{
    // Given a temperature below the warning threshold
    GivenTemperature(kCool);

    // When polling
    const auto result = unit_.Poll();

    // Then the state is normal
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), ThermalState::kNormal);
}

TEST_F(ThermalMonitorFixture, PollNotifiesSinkWhenStateChangesToWarning)
{
    // Given a temperature above the warning threshold
    GivenTemperature(kWarm);

    // Expecting exactly one notification carrying the new state
    EXPECT_CALL(sink_, OnStateChanged(ThermalState::kWarning)).Times(1);

    // When polling
    static_cast<void>(unit_.Poll());
}

TEST_F(ThermalMonitorFixture, PollDoesNotNotifySinkWhenStateIsUnchanged)
{
    // Given a monitor that is already in the warning state
    GivenTemperature(kWarm);
    static_cast<void>(unit_.Poll());

    // Expecting no further notification
    EXPECT_CALL(sink_, OnStateChanged(_)).Times(0);

    // When polling again at the same temperature
    static_cast<void>(unit_.Poll());
}

TEST_F(ThermalMonitorFixture, PollHoldsWarningWhileTemperatureIsWithinHysteresis)
{
    // Given a monitor in the warning state
    GivenTemperature(kWarm);
    static_cast<void>(unit_.Poll());

    // When the temperature falls below the threshold by less than the hysteresis
    GivenTemperature(kJustBelowWarning);
    const auto result = unit_.Poll();

    // Then the state is still warning
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), ThermalState::kWarning);
}

TEST_F(ThermalMonitorFixture, PollReturnsToNormalOnceTemperatureIsBelowHysteresisBand)
{
    // Given a monitor in the warning state
    GivenTemperature(kWarm);
    static_cast<void>(unit_.Poll());

    // When the temperature falls below the threshold by more than the hysteresis
    GivenTemperature(kWellBelowWarning);
    const auto result = unit_.Poll();

    // Then the state is normal again
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), ThermalState::kNormal);
}

TEST_F(ThermalMonitorFixture, PollEntersCriticalDirectlyFromNormal)
{
    // Given a temperature above the critical threshold
    GivenTemperature(kHot);

    // When polling
    const auto result = unit_.Poll();

    // Then the state is critical
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), ThermalState::kCritical);
}

TEST_F(ThermalMonitorFixture, PollForwardsSourceErrorAndKeepsState)
{
    // Given a monitor in the warning state whose source then fails
    GivenTemperature(kWarm);
    static_cast<void>(unit_.Poll());
    ON_CALL(source_, Read())
        .WillByDefault(Return(Result<MilliCelsius>{MakeUnexpected(ThermalErrc::kSensorUnavailable)}));

    // Expecting no notification
    EXPECT_CALL(sink_, OnStateChanged(_)).Times(0);

    // When polling
    const auto result = unit_.Poll();

    // Then the source's error is returned and the state is unchanged
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kSensorUnavailable);
    EXPECT_EQ(unit_.State(), ThermalState::kWarning);
}

}  // namespace
}  // namespace example::thermal
