# POSIX profile skeleton

A small, complete component written to the POSIX profile. It reads a temperature from a file, classifies it as normal, warning or critical with hysteresis, and reports each change of state.

It exists to be imitated. Copy its shape; the thermal domain is incidental.

## Build, test, lint

Requires a C++17 compiler, CMake 3.25 or newer, and network access on first configure (GoogleTest is fetched).

```bash
# Build with warnings as errors and run the tests
cmake -S . -B build && cmake --build build && ctest --test-dir build

# Same, under AddressSanitizer and UndefinedBehaviorSanitizer
cmake -S . -B build-san -DSKELETON_SANITIZE=ON && cmake --build build-san && ctest --test-dir build-san

# Format check
clang-format --dry-run --Werror vocabulary/*.h osal/*.h osal/*.cpp thermal/*.h thermal/*.cpp

# Lint the production sources (headers are covered through them)
clang-tidy -p build osal/file_impl.cpp thermal/thermal_errc.cpp \
    thermal/sysfs_temperature_source.cpp thermal/thermal_monitor.cpp
```

## What each file demonstrates

| File | Shows |
|---|---|
| `vocabulary/result.h`, `span.h`, `contract.h`, `log.h` | Default bindings for the vocabulary roles. Replace with the target codebase's types. |
| `osal/file.h` | An OS abstraction interface: public virtual destructor, `const noexcept` methods returning Results. |
| `osal/file_impl.cpp` | The only POSIX calls in the tree; `errno` translated in one place; a precondition; a justified suppression. |
| `osal/file_mock.h` | A gMock mock beside its interface. |
| `osal/file_impl_test.cpp` | Testing an OS abstraction against the real OS; a death test for a precondition. |
| `thermal/thermal_errc.h`, `.cpp` | A module's error enum, its error domain, and `MakeError`. |
| `thermal/temperature_source.h` | An interface and a strong type for a quantity with a unit. |
| `thermal/sysfs_temperature_source.h`, `.cpp` | `Create()` factory, fixed-capacity storage, validation of external input, error translation at a module boundary, logging once. |
| `thermal/thermal_monitor.h`, `.cpp` | A stateful component: validated configuration, injected collaborators, documented thread safety and lifetimes, errors forwarded without re-logging. |
| `thermal/*_test.cpp` | Given / When / Then tests, fixture helpers, `ON_CALL` for defaults and `EXPECT_CALL` for the interaction under test. |
| `CMakeLists.txt` | Strict warnings as errors, sanitizer option, GoogleTest kept out of the project's warning set. |
| `.clang-format`, `.clang-tidy` | Layout and naming enforced by tools. |

## What it does not show

Threads, locks, cancellation, allocation through a memory resource, and inter-process communication. The rules for those are in `../references/`; the skeleton stays small on purpose.
