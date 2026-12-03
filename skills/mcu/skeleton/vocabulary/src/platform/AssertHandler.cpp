// Licence header: replace with your project's header.
#include "platform/AssertHandler.h"

#include <etl/error_handler.h>
#include <etl/exception.h>

#include <cstdio>
#include <cstdlib>

namespace platform
{
namespace
{
void onAssertFailed(::etl::exception const& failure)
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg,cert-err33-c): last output before abort
    (void)fprintf(
        stderr,
        "Assertion failed: %s (%s:%d)\n",
        failure.what(),
        failure.file_name(),
        static_cast<int>(failure.line_number()));
    abort();
}

} // namespace

void installAssertHandler() { ::etl::set_assert_function(&onAssertFailed); }

} // namespace platform
