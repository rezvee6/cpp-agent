# Naming and tooling

If the target codebase has its own written style guide, follow it instead of the naming table. Never mix styles within a module; in a legacy module that is consistent with itself, stay consistent with it.

## Names

| Thing | Style | Example |
|---|---|---|
| Type, alias, enum | `UpperCamelCase` | `VoltageMonitor`, `ContextType` |
| Interface | `I` + `UpperCamelCase` | `IAnalogInput` |
| Mock | Interface name without `I`, plus `Mock` | `AnalogInputMock` |
| Function, method | `lowerCamelCase`, a verb | `readMillivolts()`, `takeCount()` |
| Variable, parameter | `lowerCamelCase`, no prefix | `averageMv` |
| Member of a class | `_lowerCamelCase` | `_debounceCounter` |
| Member of a plain data struct | `lowerCamelCase` | `cycleTimeMs` |
| Constant with static storage, enumerator | `ALL_CAPS` | `FILTER_LENGTH`, `SENSOR_FAULT` |
| Local constant | As a variable | `target` |
| Boolean | Starts with `is` or `has`; never negated | `isDue`, not `notReady` |
| Namespace | all lowercase | `voltage` |
| Module (folder) | `lowerCamelCase` | `voltage`, `asyncFreeRtos` |
| File | Named after the class, `.h` / `.cpp` | `VoltageMonitor.h` |

Names are English, reveal intent, and are as short as they can be while doing so. One word per concept: do not mix `get`, `fetch` and `retrieve`. Do not repeat the type in a method name: `send(frame)`, not `sendFrame(frame)`. No Hungarian notation.

## A module

```
voltage/
├── include/voltage/     public headers, folder mirrors the namespace
├── src/voltage/         sources
├── mock/include/voltage/   gMock mocks of this module's interfaces
├── test/src/voltage/    unit tests
├── doc/                 module documentation
└── CMakeLists.txt
```

- One class per header and source pair.
- `#pragma once`.
- First line: the project's licence header.
- Include the module's own headers with quotes, other modules' and external headers with angle brackets, standard headers last.
- Helpers used by one source file go in an anonymous namespace in that file.
- Refer to other namespaces from the root: `::async::execute`, `::etl::array`.

## Comments

- Doxygen on every public class and method: what it does, and where relevant the context it runs on, ISR safety, and whether it blocks.
- Inside functions, comment why, not what.
- Each configuration field: unit and valid range.

## The gates

Run in this order. Commands for the skeleton are in `skeleton/README.md`.

1. **Format.** `clang-format -i` on every changed file. Never format by hand. Configuration: `skeleton/.clang-format`.
2. **Build.** Warnings as errors, including for tests. Production code is compiled with `-fno-exceptions -fno-rtti -fno-threadsafe-statics` on the host too, so code that needs them fails here and not only in the target build.
3. **Test.** Normal build, then under sanitizers.
4. **No-heap check.** `skeleton/cmake/CheckNoHeap.cmake` on each production library.
5. **Lint.** `clang-tidy` on every changed source and on a source that includes each changed header. Configuration: `skeleton/.clang-tidy`, which also enforces the naming table, including the `I` prefix on interfaces.

## Suppressing a finding

First try to change the code so the finding goes away. If the construct is really needed:

```cpp
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg,cert-err33-c): host back end only
(void)fprintf(stderr, "%s %s: %s\n", levelName(level), component.name, line);
```

- Name the specific check. Never a bare `NOLINT`.
- One line, and keep the comment short enough that the formatter does not wrap it away from the line it applies to.
- Say why the construct is needed or why it is safe.
- When a module has been cleaned of a check, enable that check for the module so it stays clean.

## Third-party code

Treat it with the same care as your own, keep it out of the lint scope by configuration, and do not add a dependency without checking that the project permits it.
