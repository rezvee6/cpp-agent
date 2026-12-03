# Errors and logging

## Sort every failure into one of three tiers first

| Tier | Example | What to do |
|---|---|---|
| Recoverable | File missing, sensor busy, malformed input, invalid configuration | Return it in a Result |
| Contract violation | Null where the documentation says non-null; call before initialisation | Precondition; the process terminates |
| Fatal | Invariant found broken, memory corruption detected | Log at fatal level, then terminate |

"Absent" is not a failure. If having no value is normal, return an Optional.

Input from outside the process is never a contract. File content, messages, configuration and command-line arguments are validated and rejected with an error. See `Parse()` in `skeleton/thermal/sysfs_temperature_source.cpp`.

## Error codes

- One `enum class` per module, with the project's error-code underlying type, enumerators `kPascalCase`, starting at 1. See `skeleton/thermal/thermal_errc.h`.
- One error domain per module, a `final` class with static storage that turns a code into text. See `skeleton/thermal/thermal_errc.cpp`.
- One `MakeError(Errc, message)` free function in the module's namespace, found by argument-dependent lookup.
- Convert at module boundaries. A caller of the thermal module sees thermal errors, not file errors. The translation is one `if` at the place the lower-level call is made.

## Returning and checking

```cpp
Result<MilliCelsius> Read() const noexcept;          // value or error
ResultBlank Configure(const Config& config) noexcept; // success or error

const auto reading = source.Read();
if (!reading.has_value())
{
    return Unexpected<Error>{reading.error()};        // forward unchanged
}
Use(reading.value());
```

- Check on the line after the call. Do not carry an unchecked Result around.
- Forward an error unchanged when the caller can act on it as it is; translate it when the caller should not know about the layer below.
- Never call `value()` without having checked `has_value()`. Doing so is a contract violation and terminates.
- To discard a result on purpose, write `static_cast<void>(...)`. It should be rare and obvious why.

## `noexcept`

Every function is `noexcept`, including constructors, destructors and overrides. The point is not optimisation: it turns any exception from a library into immediate termination at a known place.

## Logging

- Use the Logger role. No `printf`, `std::cout` or `std::cerr` in component code.
- Log an error once, at the point where it becomes an error for your caller. In the skeleton, `SysfsTemperatureSource::Read()` logs the failed file read; `ThermalMonitor::Poll()` forwards the error and logs nothing.
- Put the facts needed to act in the message: which instance, which path or ID, and the lower-level error's own text.
- Do not log failures you handle yourself.
- No periodic informational logs unless rate-limited.
- A fatal log is always followed by termination. Logging "fatal" and continuing is a defect.
