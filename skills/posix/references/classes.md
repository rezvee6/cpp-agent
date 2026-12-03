# Classes and interfaces

## An interface

See `skeleton/thermal/temperature_source.h` and `skeleton/osal/file.h`.

- Plain name, no `I` prefix: `TemperatureSource`.
- Public `virtual` destructor, defaulted, so deleting through the interface is well defined.
- Default constructor public and `noexcept`; copy and move operations `protected` and defaulted, so derived classes can copy but nobody slices through the base.
- Every method pure virtual, `noexcept`, and documented: what it returns, each error it can return, and any thread-safety or blocking constraint on implementers.
- The class comment states the thread-safety guarantee.

## An implementation

See `skeleton/thermal/sysfs_temperature_source.h` and `skeleton/thermal/thermal_monitor.h`.

- `final`.
- Named for what distinguishes it (`SysfsTemperatureSource`), or `NameImpl` when there is one production implementation (`FileImpl`).
- `override` on every overriding method; never repeat `virtual`.
- Declares none of the five special members if it owns nothing that needs them. If it declares one, it declares, defaults or deletes all five.
- A type whose address is registered elsewhere deletes copy and move.

## Construction that can fail

```cpp
class ThermalMonitor final
{
  public:
    static Result<ThermalMonitor> Create(const TemperatureSource& source,
                                         AlarmSink& sink,
                                         const ThermalConfig& config) noexcept;
  private:
    ThermalMonitor(const TemperatureSource& source, AlarmSink& sink, const ThermalConfig& config) noexcept;
};
```

- `Create()` validates every argument and returns an error for each violation.
- The constructor is private, cannot fail, and only stores what was validated.
- There is no `Init()` to forget and no half-constructed state.
- If the type cannot be moved (it holds a mutex, or its address is registered), return `Result<std::unique_ptr<T>>` allocated from the supplied memory resource.

## Layout of a class

1. `public`, then `protected`, then `private`.
2. Within each: type aliases and constants, static factories, constructors, destructor, methods, data members.
3. Define members in the `.cpp` in the same order.
4. Constructor initialisers in declaration order.
5. Data members last, each with a one-line comment when its meaning or a sentinel value is not obvious.

## Plain data

Use a `struct` when members can vary independently and there is no invariant; members have no trailing underscore. Document each field's valid range. Validate the struct where it enters a class, not inside the struct. See `ThermalConfig` and `IsValid()` in the skeleton.

## When to use virtual functions

Use an interface where a test needs to substitute the collaborator or where there is more than one implementation. Do not add an interface for a class that has neither.
