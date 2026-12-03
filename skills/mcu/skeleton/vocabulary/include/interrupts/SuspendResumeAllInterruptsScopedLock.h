// Licence header: replace with your project's header.
#pragma once

/**
 * \file
 * Stand-in for the interrupt critical-section role. On a target this masks interrupts and
 * restores the previous mask; on the host it only counts, so tests can check its use.
 */

#include <cstdint>

namespace interrupts
{
namespace host
{
/// Number of locks currently held. Zero outside any critical section.
uint32_t lockDepth();

/// Number of locks taken since the last reset.
uint32_t lockCount();

void reset();

void enter();
void leave();

} // namespace host

/// Masks all interrupts for the lifetime of the object. Keep the scope to a few instructions.
class SuspendResumeAllInterruptsScopedLock
{
public:
    SuspendResumeAllInterruptsScopedLock() { host::enter(); }

    ~SuspendResumeAllInterruptsScopedLock() { host::leave(); }

    SuspendResumeAllInterruptsScopedLock(SuspendResumeAllInterruptsScopedLock const&) = delete;
    SuspendResumeAllInterruptsScopedLock& operator=(SuspendResumeAllInterruptsScopedLock const&)
        = delete;
};

} // namespace interrupts
