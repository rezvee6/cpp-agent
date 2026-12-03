// Licence header: replace with your project's header.
#include "osal/file_impl.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>

namespace example::osal
{
namespace
{

class FileImplFixture : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        path_ =
            ::testing::TempDir() + "file_impl_test_" + ::testing::UnitTest::GetInstance()->current_test_info()->name();
    }

    void TearDown() override
    {
        static_cast<void>(std::remove(path_.c_str()));
    }

    void GivenFileWithContent(const std::string_view content) const
    {
        std::ofstream stream{path_, std::ios::binary | std::ios::trunc};
        stream << content;
    }

    std::string path_{};
    std::array<char, 8U> buffer_{};
    FileImpl unit_{};
};

TEST_F(FileImplFixture, ReadReturnsContentOfExistingFile)
{
    // Given a file shorter than the buffer
    GivenFileWithContent("abc");

    // When reading it
    const auto result = unit_.Read(path_.c_str(), buffer_);

    // Then its bytes and their count are returned
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ((std::string_view{buffer_.data(), result.value()}), "abc");
}

TEST_F(FileImplFixture, ReadReturnsAtMostBufferSizeBytes)
{
    // Given a file longer than the buffer
    GivenFileWithContent("0123456789");

    // When reading it
    const auto result = unit_.Read(path_.c_str(), buffer_);

    // Then only as many bytes as fit are returned
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), buffer_.size());
}

TEST_F(FileImplFixture, ReadReportsNotFoundForMissingFile)
{
    // Given no file at the path

    // When reading it
    const auto result = unit_.Read(path_.c_str(), buffer_);

    // Then the error is kNotFound
    ASSERT_FALSE(result.has_value());
    EXPECT_TRUE(result.error() == FileErrc::kNotFound);
}

using FileImplDeathTest = FileImplFixture;

TEST_F(FileImplDeathTest, ReadTerminatesWhenPathIsNull)
{
    // Given a null path, which violates the precondition of Read()

    // When reading, Then the process terminates
    EXPECT_DEATH(static_cast<void>(unit_.Read(nullptr, buffer_)), "Precondition violated");
}

}  // namespace
}  // namespace example::osal
