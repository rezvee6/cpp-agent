# Errors and logging

## Sort every failure into one of three kinds first

| Kind | Example | What to do |
|---|---|---|
| Recoverable | Converter not ready, queue full, request malformed, value out of range | Return an error enum or an expected |
| Programming error | Invalid configuration, index out of range by construction, call in the wrong state | Assert |
| Hardware fault | Sensor stops answering, bus goes off | Enter a defined degraded state and report it; keep running |

"Absent" is not a failure. If having no value is normal, return an optional.

There is no "fatal error, terminate the process" on a microcontroller. A failed assert ends in the assert handler, which resets the controller. Everything else must leave the system in a state it can continue from.

## Returning errors

```cpp
enum class AnalogInputError : uint8_t
{
    NOT_READY,
    CONVERSION_FAILED
};

virtual ::etl::expected<uint16_t, AnalogInputError> readMillivolts() = 0;
```

- One `enum class : uint8_t` per interface or class, declared beside it. Enumerators `ALL_CAPS`.
- With a value: the expected role. Without a value: return the enum, with an explicit success enumerator.
- Check on the line after the call. `has_value()` before `value()`.
- To discard a result on purpose, write `(void)`. It should be rare and obvious why.
- Never store an error in a member and offer a getter for it. The caller gets the result of an action from the action.

See `skeleton/voltage/include/voltage/IAnalogInput.h` and `execute()` in `skeleton/voltage/src/voltage/VoltageMonitor.cpp`.

## Asserts

```cpp
ETL_ASSERT(isValid(_config), ETL_ERROR_GENERIC("invalid voltage monitor configuration"));
```

- For conditions that can only be false because of a bug.
- Never on external input. A diagnostic request with a bad length gets a negative response; a bus frame with a bad checksum is dropped and counted.
- Prefer `static_assert` wherever the condition is known at compile time. A configuration checked by `static_assert` cannot reach the target in an invalid state.
- Be very careful adding an assert to a path that is not exhaustively tested: on a fielded device it is a reset.

## Degraded states

A component whose input can fail has an explicit state for it, entered after a configured number of consecutive failures and left when the input recovers. See `SENSOR_FAULT` in the skeleton: the monitor reports the state once, clears its filter, and resumes by itself when readings return.

## Logging

- Use the logger role with the module's component as the first argument. No `printf`.
- Format strings are literals. This keeps the option of replacing them with IDs to save flash.
- Log on a change of condition, not on every cycle. A fault that persists for an hour produces one line, not 360,000. The skeleton has a test for exactly this.
- Never log from an ISR. Set a flag or counter and log from task context.
- Log an error where it is first known to be one. Layers above do not log it again.
- Include the values needed to act: which instance, which ID, expected against actual.
