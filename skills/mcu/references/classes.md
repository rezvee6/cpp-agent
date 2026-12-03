# Classes and interfaces

## An interface

See `skeleton/voltage/include/voltage/IAnalogInput.h` and `skeleton/voltage/include/voltage/IVoltageListener.h`.

```cpp
class IVoltageListener
{
public:
    virtual void voltageStateChanged(VoltageState state) = 0;

protected:
    ~IVoltageListener() = default;
};
```

- Name starts with a capital `I`.
- Pure virtual methods only. No data, no implementation.
- **Protected, non-virtual destructor.** With static allocation nothing is deleted through an interface pointer. Making the destructor protected turns an attempt into a compile error, and leaving it non-virtual keeps it out of every vtable.
- Each method states whether it is ISR safe, on which context a callback is invoked, and whether it may block.
- Keep it minimal: only what the intended use needs.
- For an interface on a hot path with one implementation per platform, prefer a static interface: implementations do not inherit, and where the compiler supports C++20 a concept plus a `static_assert` checks that each implementation fits. Use the virtual form where a test must substitute a mock.

## A class

See `skeleton/voltage/include/voltage/VoltageMonitor.h`.

- `final`, unless it is designed as a base. If nothing derives from it, it is `final`.
- Public non-virtual destructor, normally implicit.
- Copy constructor and copy assignment deleted for anything with identity: components, drivers, anything that registers itself.
- `override` on every overriding method.
- Use `class` when there is an invariant, `struct` when the members can vary independently.
- Avoid setters. Configure through the constructor.
- Boolean accessors are `const` and start with `is` or `has`.

## Construction

```cpp
VoltageMonitor::VoltageMonitor(
    ::async::ContextType const context,
    IAnalogInput& input,
    IVoltageListener& listener,
    VoltageMonitorConfig const& config)
: _context(context)
, _input(input)
, _listener(listener)
, _config(config)
, _timeout()
...
{
    setTransitionContext(context);
}
```

- Every member is initialised in the initialiser list, in declaration order.
- The body is empty, apart from registering the transition context. A constructor cannot report failure, and it runs during static initialisation when nothing else is ready.
- No hardware access, no registration with other objects, no scheduling in a constructor. Those belong in `init()` and `run()`.
- An action that can fail returns its result from the function that performs it:

```cpp
auto const result = connection.init();     // good: action and result on one line
if (result != Connection::ErrorCode::OK) { ... }
```

  Do not perform the action in the constructor and offer `getLastError()` afterwards.

## Configuration

See `skeleton/voltage/include/voltage/VoltageMonitorConfig.h`.

- A plain `struct` with public members, no underscore prefix, each documented with its unit and valid range.
- A `constexpr bool isValid(Config const&)` beside it.
- Each instance is a `constexpr` constant with a `static_assert(isValid(...))` directly after it. An invalid configuration then fails the build.
- The component also asserts validity in `init()`, in case an instance was created without the `static_assert`.
- Keep platform-specific tables (pins, channels, bus IDs) in a separate configuration source per platform, never in the driver or the component.
