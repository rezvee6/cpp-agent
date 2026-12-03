# MCU profile skeleton

A small, complete module written to the MCU profile. `VoltageMonitor` samples an analog input at a fixed rate, filters it, and reports undervoltage and sensor faults with debouncing and hysteresis. `EdgeCounter` shows how a value written in an interrupt is handed to task context.

It exists to be imitated. Copy its shape; the voltage domain is incidental.

It runs on a PC. There is no target toolchain or board support here: the module only knows interfaces, which is the point.

## Build, test, lint

Requires a C++17 compiler, CMake 3.25 or newer, and network access on first configure (the Embedded Template Library and GoogleTest are fetched).

```bash
# Build with warnings as errors, run the tests and the no-heap checks
cmake -S . -B build && cmake --build build && ctest --test-dir build

# Same, under AddressSanitizer and UndefinedBehaviorSanitizer
cmake -S . -B build-san -DSKELETON_SANITIZE=ON && cmake --build build-san && ctest --test-dir build-san

# Format check
clang-format --dry-run --Werror $(find etlProfile vocabulary voltage -name '*.h' -o -name '*.cpp')

# Lint the production sources (headers are covered through them)
clang-tidy -p build $(find vocabulary/src voltage/src -name '*.cpp')
```

## What each part demonstrates

| Path | Shows |
|---|---|
| `voltage/include/voltage/IAnalogInput.h` | A BSP interface: `I` prefix, protected non-virtual destructor, an error enum, an expected return, ISR safety stated. |
| `voltage/include/voltage/IVoltageListener.h` | A callback interface that states which context calls it. |
| `voltage/include/voltage/VoltageMonitorConfig.h` | Configuration as plain data with a `constexpr` validity check for `static_assert`. |
| `voltage/include/voltage/VoltageMonitor.h`, `voltage/src/voltage/VoltageMonitor.cpp` | A lifecycle component: constructor that only stores, `init`/`run`/`shutdown`, periodic work through a member timeout, fixed-size filter, debounce, a degraded state, an assert, logging once. |
| `voltage/include/voltage/EdgeCounter.h`, `voltage/src/voltage/EdgeCounter.cpp` | ISR hand-off: a minimal ISR-safe function and a task-side read inside a scoped interrupt lock. |
| `voltage/include/voltage/Logger.h` | The module's logger component. |
| `voltage/mock/` | A gMock mock for every interface of the module. |
| `voltage/test/` | Described tests, strict mocks, deterministic time, boundary tests one cycle either side of each transition, a death test for the assert. |
| `cmake/CheckNoHeap.cmake` | The no-heap rule as a test on the built library. |
| `CMakeLists.txt` | Warnings as errors; target flags (`-fno-exceptions -fno-rtti -fno-threadsafe-statics`) on production code; third-party headers kept out of the warning set. |
| `.clang-format`, `.clang-tidy` | Layout and naming enforced by tools. |
| `etlProfile/etl_profile.h` | ETL configured so a failed assert calls the installed handler. |
| `vocabulary/` | Host stand-ins for the framework roles (scheduler, lifecycle, interrupt lock, logger, assert handler). Not for shipping; see `../vocabulary.md`. |

## What it does not show

A diagnostic (UDS) job, bus communication, a static (concept-checked) BSP interface, a real target build, and asynchronous lifecycle transitions that complete from a callback. The rules for those are in `../references/`.
