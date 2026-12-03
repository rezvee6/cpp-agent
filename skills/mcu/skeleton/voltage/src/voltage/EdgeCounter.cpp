// Licence header: replace with your project's header.
#include "voltage/EdgeCounter.h"

#include <interrupts/SuspendResumeAllInterruptsScopedLock.h>

#include <limits>

namespace voltage
{
void EdgeCounter::onEdgeFromIsr()
{
    uint32_t const count = _count;
    if (count < ::std::numeric_limits<uint32_t>::max())
    {
        _count = count + 1U;
    }
}

uint32_t EdgeCounter::takeCount()
{
    // Read and reset must not be separated by an edge interrupt.
    ::interrupts::SuspendResumeAllInterruptsScopedLock const lock;
    uint32_t const count = _count;
    _count               = 0U;
    return count;
}

} // namespace voltage
