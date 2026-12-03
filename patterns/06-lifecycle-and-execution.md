# 06 Lifecycle and execution

## What all four agree on

- Start-up and shut-down are explicit and ordered. Nothing important happens in static initialisers or destructors of globals.
- Static initialisation order is never relied on across translation units.
- A component can be shut down as cleanly as it was started; shutdown is designed, not an afterthought.
- Long-running work is driven by the framework's scheduler or executor, not by ad hoc threads or busy loops.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Lifecycle model | Formal: every component implements `ILifecycleComponent` with `INIT`, `RUN`, `SHUTDOWN` transitions; a `LifecycleManager` runs them in run levels | A daemon (RouDi) plus a per-process runtime; ordered construction and teardown | Process-level; components built by factories, cancelled by `stop_token` | Left to the application; modules expose `constexpr` construction and explicit `Init()` |
| Transition completion | Asynchronous: the component calls `transitionDone()` when finished | Synchronous | Synchronous | Synchronous or task-based |
| Where a transition runs | The component names the context for each transition (`getTransitionContext`) | Calling thread | Calling thread or executor | Dispatcher |
| Periodic work | `async::scheduleAtFixedRate(context, runnable, timeout, period, unit)` | Timers, wait sets | Executors, delayed tasks | `pw_async2` tasks, timers |
| Async model | Runnables posted to contexts; caller owns the timeout object | Callbacks and wait sets | Executor plus futures | Poll-based futures (`Poll<T>`, ~485 uses), optional coroutines |
| Static objects | `::etl::singleton_base`; placement new into static storage; `-fno-threadsafe-statics` | `StaticLifetimeGuard`, `ScopedStatic` | Static-destruction guard to keep singletons alive during teardown | `PW_CONSTINIT`, `NoDestructor` |
| Globals | Avoided | Avoided; guarded where unavoidable | Mutable globals not used (MISRA) | Constant-initialised only |

## Where they differ

**OpenBSW has the only formal component lifecycle**, and it is the pattern most ECU components need. Three properties make it worth copying:

1. A transition is asynchronous. `startTransition()` returns immediately and the component reports completion later, so a slow start-up (waiting for a bus, a storage read) never blocks the manager.
2. Each component chooses the task context in which each transition runs, so initialisation happens on the same context that will later own the data.
3. Components are grouped into run levels, so start-up and shutdown proceed level by level in a defined order.

Convenience bases (`AsyncLifecycleComponent`, `SingleContextLifecycleComponent`, `SimpleLifecycleComponent`) cover the common shapes so a component implements three small functions.

**Caller-owned timeouts.** OpenBSW's scheduling functions take a reference to a timeout object the caller must keep alive. That removes any allocation from the scheduler and makes cancellation a matter of the caller's own object. Pigweed's poll-based tasks follow the same principle: the task object is caller-owned, and the dispatcher only holds a reference.

**The static-destruction problem** is solved three different ways and never ignored. On an MCU the objects are never destroyed, so OpenBSW turns off thread-safe statics and constructs into static storage. On POSIX, iceoryx and S-CORE both add guards so a singleton cannot be destroyed while another static's destructor still uses it. Pigweed requires constant initialisation and suppresses destruction.

## Illustration

MCU profile component skeleton:

```cpp
class DoorControl final
: public ::lifecycle::AsyncLifecycleComponent
, private ::async::IRunnable
{
public:
    explicit DoorControl(::async::ContextType context);

    void init() override;      // acquire resources, then transitionDone()
    void run() override;       // scheduleAtFixedRate(_context, *this, _timeout, ...), then transitionDone()
    void shutdown() override;  // _timeout.cancel(), then transitionDone()

private:
    void execute() override;   // the periodic work, always on _context

    ::async::ContextType const _context;
    ::async::TimeoutType _timeout;
};
```

The constructor stores the context and calls `setTransitionContext(context)`, nothing else.

## Where to look

- `openbsw/libs/bsw/lifecycle/include/lifecycle/ILifecycleComponent.h`: the interface.
- `openbsw/executables/referenceApp/application/src/systems/SysAdminSystem.cpp`: a complete small component, the model for the skeleton above.
- `openbsw/libs/bsw/lifecycle/include/lifecycle/AsyncLifecycleComponent.h`: the base most components derive from.
- `openbsw/libs/bsw/async/include/async/Async.h`.
- `iceoryx/iceoryx_hoofs/design/include/iox/static_lifetime_guard.hpp`.
- `score-baselibs/score/concurrency`: executor and delayed-task types.
- `pigweed/pw_async2`: poll-based tasks and dispatcher.

## Rule

**MCU profile.** Every component derives from a lifecycle base and implements `init`, `run`, `shutdown`. Each ends by calling `transitionDone()`, possibly later from a callback. In the constructor, store references and set the transition context; nothing else. Start periodic work in `run` with a timeout object that is a member; cancel it in `shutdown`. Assign the component to a run level that reflects what it depends on.

**POSIX profile.** Construct through factories at start-up in dependency order, and hold components by `std::unique_ptr` in the owner that defines their lifetime. Pass a stop token to anything that runs. Destroy in reverse order. Guard any singleton against use during static destruction.

**Both.** No logic in static initialisers. No dependence on initialisation order across files. Every `init` has a matching, tested `shutdown`.
