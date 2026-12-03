// Licence header: replace with your project's header.
#pragma once

/**
 * \file
 * Stand-in for the task-context and scheduling role. The API shape follows Eclipse OpenBSW's
 * async library; the implementation is a host-only scheduler written for this skeleton.
 * In a real codebase, use the framework's own header and delete this one (see ../vocabulary.md).
 */

#include <cstdint>

namespace async
{
/// Identifies a task context. Code posted to one context never runs concurrently with itself.
using ContextType = uint8_t;

/// A unit of work that can be posted to a context.
class IRunnable
{
public:
    virtual void execute() = 0;

protected:
    ~IRunnable() = default;
};

using RunnableType = IRunnable;

enum class TimeUnit : uint8_t
{
    MICROSECONDS,
    MILLISECONDS,
    SECONDS
};

using TimeUnitType = TimeUnit;

/**
 * Handle for scheduled work. The caller owns it and must keep it alive while it is scheduled,
 * so the scheduler itself needs no memory.
 */
class TimeoutType
{
public:
    TimeoutType()                              = default;
    TimeoutType(TimeoutType const&)            = delete;
    TimeoutType& operator=(TimeoutType const&) = delete;

    /// Stops the scheduled work. Safe to call when nothing is scheduled.
    void cancel();

    // The remaining members are for the scheduler implementation only.
    TimeoutType* next      = nullptr;
    RunnableType* runnable = nullptr;
    uint64_t dueTimeUs     = 0U;
    uint64_t periodUs      = 0U;
    bool isActive          = false;
};

} // namespace async
