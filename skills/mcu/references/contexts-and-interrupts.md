# Contexts, lifecycle and interrupts

## One component, one context

A context is a task-level execution lane: code posted to it never runs concurrently with other code on the same context. Give each component exactly one and say which in the class comment. Then its members need no locking at all.

- Never call a component's methods from another context. Post a runnable to the component's own context with `::async::execute`.
- A listener callback runs on the context of whoever calls it. Document that on the interface. A listener that needs its own context posts to it.
- A handler returns quickly. Work that takes long is split into steps or deferred with a timeout.
- Locks are for data shared with an interrupt, not for data shared between components.

## The lifecycle

See `skeleton/voltage/src/voltage/VoltageMonitor.cpp`.

| Transition | Do | Do not |
|---|---|---|
| Constructor | Store references, set the transition context | Touch hardware, schedule, register, assert on configuration |
| `init()` | Assert configuration, reset state, acquire resources | Start periodic work |
| `run()` | Start periodic work and listen for events | Block |
| `shutdown()` | Cancel every timeout, stop listening, leave hardware safe | Leave anything scheduled |

- Every transition ends by calling `transitionDone()`. If a transition must wait for something (a bus coming up, a stored value being read), return and call `transitionDone()` later from the callback. Never block inside a transition.
- Whatever `run()` starts, `shutdown()` stops. Write the pair together and test it.
- Place the component in a run level above everything it depends on.

## Periodic work

```cpp
void VoltageMonitor::run()
{
    ::async::scheduleAtFixedRate(
        _context, *this, _timeout, _config.cycleTimeMs, ::async::TimeUnit::MILLISECONDS);
    transitionDone();
}

void VoltageMonitor::shutdown()
{
    _timeout.cancel();
    transitionDone();
}
```

- The component derives privately from the runnable interface and implements `execute()`.
- The timeout handle is a member. The scheduler links it into a list and allocates nothing, so the handle must live as long as it is scheduled.
- The cycle time comes from the configuration, not from a literal.
- `execute()` does one cycle of work and returns.

## Interrupts

See `skeleton/voltage/include/voltage/EdgeCounter.h` and its source.

A function that may be called from an ISR:

- says so, in its name (`onEdgeFromIsr`) or in a "\note ISR safe" line;
- does not block, take a lock that is not interrupt safe, allocate, or log;
- does the minimum: store a value, bump a counter, set a flag. Processing happens in task context.

A function with no statement about ISR safety is not ISR safe. An override of a method documented as ISR safe must be ISR safe too.

Task-side access to data that an ISR writes:

```cpp
uint32_t EdgeCounter::takeCount()
{
    // Read and reset must not be separated by an edge interrupt.
    ::interrupts::SuspendResumeAllInterruptsScopedLock const lock;
    uint32_t const count = _count;
    _count               = 0U;
    return count;
}
```

- Use the scoped interrupt lock. Never call the enable and disable functions by hand.
- Hold it for a few instructions: copy out, reset, release. No calls to other objects inside it.
- Declare the shared variable `volatile` and avoid compound assignment on it.
- Being ISR safe does not make a function safe to call from a non-maskable interrupt.
- No 64-bit atomics in portable code.
