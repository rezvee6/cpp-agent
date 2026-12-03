// Licence header: replace with your project's header.
#pragma once

#include <cstdint>

/// Test control for the host scheduler. Time only moves when a test moves it.
namespace async::host
{
/// Runs everything that becomes due within the next \p milliseconds, in time order.
void advance(uint32_t milliseconds);

/// Forgets all pending and scheduled work and sets the time back to zero.
void reset();

} // namespace async::host
