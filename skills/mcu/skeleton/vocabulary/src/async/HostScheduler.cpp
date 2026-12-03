// Licence header: replace with your project's header.
#include "async/HostScheduler.h"

#include "async/Async.h"

#include <etl/error_handler.h>
#include <etl/vector.h>

namespace async
{
namespace
{
constexpr uint64_t MICROSECONDS_PER_MILLISECOND = 1000U;
constexpr uint64_t MICROSECONDS_PER_SECOND      = 1000000U;
constexpr size_t MAX_PENDING                    = 16U;

struct SchedulerState
{
    ::etl::vector<RunnableType*, MAX_PENDING> pending;
    TimeoutType* firstActive = nullptr;
    uint64_t nowUs           = 0U;
};

// Host-only test double; a target scheduler lives in the RTOS adapter instead.
SchedulerState& state()
{
    static SchedulerState instance;
    return instance;
}

uint64_t toMicroseconds(uint32_t const value, TimeUnitType const unit)
{
    switch (unit)
    {
        case TimeUnit::MICROSECONDS:
        {
            return value;
        }
        case TimeUnit::MILLISECONDS:
        {
            return static_cast<uint64_t>(value) * MICROSECONDS_PER_MILLISECOND;
        }
        default:
        {
            return static_cast<uint64_t>(value) * MICROSECONDS_PER_SECOND;
        }
    }
}

void remove(TimeoutType& timeout)
{
    TimeoutType** link = &state().firstActive;
    while (*link != nullptr)
    {
        if (*link == &timeout)
        {
            *link = timeout.next;
            break;
        }
        link = &(*link)->next;
    }
    timeout.next     = nullptr;
    timeout.isActive = false;
}

void add(
    RunnableType& runnable,
    TimeoutType& timeout,
    uint64_t const delayUs,
    uint64_t const periodUs)
{
    remove(timeout);
    timeout.runnable  = &runnable;
    timeout.dueTimeUs = state().nowUs + delayUs;
    timeout.periodUs  = periodUs;
    timeout.isActive  = true;

    // Append, so that work due at the same time runs in the order it was scheduled.
    TimeoutType** link = &state().firstActive;
    while (*link != nullptr)
    {
        link = &(*link)->next;
    }
    *link = &timeout;
}

void runPending()
{
    while (!state().pending.empty())
    {
        RunnableType* const runnable = state().pending.front();
        state().pending.erase(state().pending.begin());
        runnable->execute();
    }
}

TimeoutType* nextDue(uint64_t const untilUs)
{
    TimeoutType* earliest = nullptr;
    for (TimeoutType* timeout = state().firstActive; timeout != nullptr; timeout = timeout->next)
    {
        bool const isDue     = timeout->dueTimeUs <= untilUs;
        bool const isEarlier = (earliest == nullptr) || (timeout->dueTimeUs < earliest->dueTimeUs);
        if (isDue && isEarlier)
        {
            earliest = timeout;
        }
    }
    return earliest;
}

} // namespace

void TimeoutType::cancel() { remove(*this); }

void execute(ContextType const /* context */, RunnableType& runnable)
{
    ETL_ASSERT(!state().pending.full(), ETL_ERROR_GENERIC("too many pending runnables"));
    state().pending.push_back(&runnable);
}

void schedule(
    ContextType const /* context */,
    RunnableType& runnable,
    TimeoutType& timeout,
    uint32_t const delay,
    TimeUnitType const unit)
{
    add(runnable, timeout, toMicroseconds(delay, unit), 0U);
}

void scheduleAtFixedRate(
    ContextType const /* context */,
    RunnableType& runnable,
    TimeoutType& timeout,
    uint32_t const period,
    TimeUnitType const unit)
{
    ETL_ASSERT(period > 0U, ETL_ERROR_GENERIC("period must not be zero"));
    uint64_t const periodUs = toMicroseconds(period, unit);
    add(runnable, timeout, periodUs, periodUs);
}

namespace host
{
void advance(uint32_t const milliseconds)
{
    uint64_t const untilUs
        = state().nowUs + (static_cast<uint64_t>(milliseconds) * MICROSECONDS_PER_MILLISECOND);

    runPending();
    TimeoutType* timeout = nextDue(untilUs);
    while (timeout != nullptr)
    {
        state().nowUs           = timeout->dueTimeUs;
        RunnableType* const due = timeout->runnable;
        if (timeout->periodUs > 0U)
        {
            timeout->dueTimeUs += timeout->periodUs;
        }
        else
        {
            remove(*timeout);
        }
        due->execute();
        runPending();
        timeout = nextDue(untilUs);
    }
    state().nowUs = untilUs;
}

void reset()
{
    while (state().firstActive != nullptr)
    {
        remove(*state().firstActive);
    }
    state().pending.clear();
    state().nowUs = 0U;
}

} // namespace host
} // namespace async
