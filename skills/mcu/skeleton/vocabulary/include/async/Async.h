// Licence header: replace with your project's header.
#pragma once

#include "async/Types.h"

namespace async
{
/// Runs \p runnable once on \p context as soon as possible.
void execute(ContextType context, RunnableType& runnable);

/// Runs \p runnable once on \p context after \p delay.
void schedule(
    ContextType context,
    RunnableType& runnable,
    TimeoutType& timeout,
    uint32_t delay,
    TimeUnitType unit);

/// Runs \p runnable on \p context every \p period until \p timeout is cancelled.
void scheduleAtFixedRate(
    ContextType context,
    RunnableType& runnable,
    TimeoutType& timeout,
    uint32_t period,
    TimeUnitType unit);

} // namespace async
