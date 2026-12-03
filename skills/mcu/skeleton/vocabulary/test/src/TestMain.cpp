// Licence header: replace with your project's header.
#include <platform/AssertHandler.h>

#include <gmock/gmock.h>

int main(int argc, char** argv)
{
    ::testing::InitGoogleMock(&argc, argv);
    // Same start-up step as on the target: a failed assertion must stop the program.
    ::platform::installAssertHandler();
    return RUN_ALL_TESTS();
}
