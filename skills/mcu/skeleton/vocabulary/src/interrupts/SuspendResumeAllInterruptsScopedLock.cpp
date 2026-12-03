// Licence header: replace with your project's header.
#include "interrupts/SuspendResumeAllInterruptsScopedLock.h"

namespace interrupts::host
{
namespace
{
struct LockState
{
    uint32_t depth = 0U;
    uint32_t count = 0U;
};

LockState& state()
{
    static LockState instance;
    return instance;
}

} // namespace

uint32_t lockDepth() { return state().depth; }

uint32_t lockCount() { return state().count; }

void reset() { state() = LockState(); }

void enter()
{
    ++state().depth;
    ++state().count;
}

void leave() { --state().depth; }

} // namespace interrupts::host
