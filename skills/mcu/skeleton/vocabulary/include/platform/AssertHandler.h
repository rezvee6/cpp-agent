// Licence header: replace with your project's header.
#pragma once

namespace platform
{
/**
 * Installs the function that runs when an ETL_ASSERT fails. Call once at start-up.
 * On a target the handler resets the controller; on the host it reports and aborts.
 */
void installAssertHandler();

} // namespace platform
