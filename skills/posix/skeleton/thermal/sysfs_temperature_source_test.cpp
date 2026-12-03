// Licence header: replace with your project's header.
#include "thermal/sysfs_temperature_source.h"

#include "osal/file_mock.h"
#include "thermal/thermal_errc.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <string_view>

namespace example::thermal
{
namespace
{

using ::testing::_;
using ::testing::Invoke;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrEq;

constexpr const char* kPath{"/sys/class/hwmon/hwmon0/temp1_input"};

TEST(SysfsTemperatureSourceCreateTest, RejectsEmptyPath)
{
    // Given an empty path
    NiceMock<osal::FileMock> file{};

    // When creating a source
    const auto result = SysfsTemperatureSource::Create(file, "");

    // Then creation fails with kInvalidConfiguration
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kInvalidConfiguration);
}

TEST(SysfsTemperatureSourceCreateTest, RejectsPathLongerThanMaximum)
{
    // Given a path one character longer than the maximum
    NiceMock<osal::FileMock> file{};
    const std::string path(SysfsTemperatureSource::kMaxPathLength + 1U, 'a');

    // When creating a source
    const auto result = SysfsTemperatureSource::Create(file, path);

    // Then creation fails with kInvalidConfiguration
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kInvalidConfiguration);
}

class SysfsTemperatureSourceFixture : public ::testing::Test
{
  protected:
    void GivenFileContent(const std::string_view content)
    {
        ON_CALL(file_, Read(_, _))
            .WillByDefault(Invoke(
                [content](const char*, const Span<char> buffer)
                {
                    const std::size_t length{std::min(content.size(), buffer.size())};
                    std::copy_n(content.data(), length, buffer.data());
                    return Result<std::size_t>{length};
                }));
    }

    NiceMock<osal::FileMock> file_{};
    SysfsTemperatureSource unit_{SysfsTemperatureSource::Create(file_, kPath).value()};
};

TEST_F(SysfsTemperatureSourceFixture, ReadPassesConfiguredPathToFile)
{
    // Given a readable file
    GivenFileContent("42000\n");

    // Expecting the configured path to be read
    EXPECT_CALL(file_, Read(StrEq(kPath), _)).Times(1);

    // When reading
    static_cast<void>(unit_.Read());
}

TEST_F(SysfsTemperatureSourceFixture, ReadParsesValueWithTrailingNewline)
{
    // Given a file holding a reading followed by a newline
    GivenFileContent("42000\n");

    // When reading
    const auto result = unit_.Read();

    // Then the value is returned
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), MilliCelsius{42000});
}

TEST_F(SysfsTemperatureSourceFixture, ReadParsesNegativeValue)
{
    // Given a file holding a temperature below zero
    GivenFileContent("-5500");

    // When reading
    const auto result = unit_.Read();

    // Then the negative value is returned
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), MilliCelsius{-5500});
}

TEST_F(SysfsTemperatureSourceFixture, ReadReportsMalformedReadingForNonNumericContent)
{
    // Given a file that does not hold a number
    GivenFileContent("42x00\n");

    // When reading
    const auto result = unit_.Read();

    // Then the reading is rejected
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kMalformedReading);
}

TEST_F(SysfsTemperatureSourceFixture, ReadReportsMalformedReadingForEmptyFile)
{
    // Given an empty file
    GivenFileContent("");

    // When reading
    const auto result = unit_.Read();

    // Then the reading is rejected
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kMalformedReading);
}

TEST_F(SysfsTemperatureSourceFixture, ReadReportsMalformedReadingForImplausibleValue)
{
    // Given a file holding a value below absolute zero
    GivenFileContent("-300000\n");

    // When reading
    const auto result = unit_.Read();

    // Then the reading is rejected
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kMalformedReading);
}

TEST_F(SysfsTemperatureSourceFixture, ReadReportsSensorUnavailableWhenFileCannotBeRead)
{
    // Given a file that cannot be opened
    ON_CALL(file_, Read(_, _)).WillByDefault(Return(Result<std::size_t>{MakeUnexpected(osal::FileErrc::kNotFound)}));

    // When reading
    const auto result = unit_.Read();

    // Then the OS error is translated into the module's own error
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == ThermalErrc::kSensorUnavailable);
}

}  // namespace
}  // namespace example::thermal
