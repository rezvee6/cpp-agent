# 07 Platform abstraction

## What all four agree on

- Application code never calls an OS, RTOS or hardware API directly. There is always a project-owned layer in between.
- That layer is the main unit-test seam: everything above it runs on a developer machine.
- Platform-specific code lives in its own directory tree, selected by the build, and never behind `#ifdef` in application code.
- Wrappers convert native error reporting (`errno`, return codes) into the project's error type at the boundary.
- Configuration (pin numbers, bus IDs, instance tables) is separated from the driver that uses it.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Layer name | BSP (`libs/bsp`, `platforms/<target>`) plus `async` adapters per RTOS | `iceoryx_platform` (per-OS headers) plus `iceoryx_hoofs/posix` wrappers | OSAL: `score/os`, one class per POSIX header | Facade and backend: `pw_sync`, `pw_chrono`, `pw_log`, `pw_assert` ... |
| Binding | Mostly link time and templates; virtual interfaces where needed | Compile time: one platform directory per OS | Run time: abstract class, `instance()` singleton, replaceable in tests | Build time: the build selects one backend per facade |
| Shape of a wrapper | `IExample` interface or concept, implemented under `platforms/` | Free call wrapped as `IOX_POSIX_CALL(fn)(args).<success criterion>.evaluate()` returning `expected` (~130 uses) | `class Unistd : public ObjectSeam<Unistd>` with pure virtuals returning `expected<T, score::os::Error>` (~1,200 uses of the error type) | Facade header defines the portable API; backend header fills in native types |
| Test substitution | Mocks shipped in each module's `mock/` folder; POSIX platform runs the whole stack on a PC | Platform layer plus mocks | `MockGuard<UnistdMock>` in the fixture swaps the singleton for the test's lifetime | Swap the backend in the build; host backends provided |
| Host execution | Reference application builds and runs on POSIX | Native | Native, plus QEMU for AArch64 | Host backends |
| Configuration | Separate `...Config.cpp` with a `const` table and an instance array, per platform | Not surveyed | Parsed deployment configuration | Not surveyed |

## Where they differ

**When is the platform chosen?** Pigweed and iceoryx fix it at build time: no virtual calls, no run-time cost, and one binary per platform. S-CORE chooses at run time through an abstract class per POSIX header, paying a virtual call per system call to get mocking with no build changes. OpenBSW uses both, and prefers the static form for anything on a hot path.

**S-CORE's seam pattern** is the most systematic for POSIX code:

- One abstract class per header (`Unistd`, `Fcntl`, `Mman`, ...), each method `const noexcept` and returning `expected`.
- `instance()` returns the production implementation.
- A test declares a `MockGuard` member; while it lives, `instance()` returns the mock.

The cost is a global access point, and the registration is documented as not thread safe. The benefit is that any class can be tested against failing system calls without constructor injection through every layer.

**iceoryx's call wrapper** solves a narrower problem well: it forces every POSIX call site to state what success looks like (return value equals zero, matches `errno`, is not `-1`), retries on `EINTR`, and yields an `expected` carrying `errno`. A call site cannot forget to check.

**Pigweed's facade rules** matter if you write a new abstraction: the public facade header must define the complete portable API with explicit types, backend types live in a nested `backend` namespace, any escape hatch to the native handle is explicit, and backend-provided constants are validated with `static_assert`.

## Where to look

- `openbsw/doc/dev/guidelines/conventions/interfaces.rst`: low-level interface conventions and the configuration split.
- `iceoryx/iceoryx_platform`: one directory per OS.
- `iceoryx/iceoryx_hoofs/posix/sync/include/iox/mutex.hpp` and its source for `IOX_POSIX_CALL` in use.
- `score-baselibs/score/os/ObjectSeam.h`: `ObjectSeam` and `MockGuard`.
- `score-baselibs/score/os/unistd.h`: a complete wrapper interface.
- `pigweed/docs/sphinx/style/cpp.rst`, section "Facades".
- `pigweed/pw_sync`, `pigweed/pw_chrono`: facades with several backends.

## Rule

**MCU profile.** Reach hardware only through a BSP interface. Put the interface (or concept) in the library and the implementation under the platform directory. Keep pin and instance tables in a separate configuration source per platform. Make sure the component builds and runs on the POSIX platform.

**POSIX profile.** Call the OS only through the OSAL class for that header; add a method there if one is missing. Never include a raw POSIX header in component code. In tests, substitute with a mock guard and exercise the failure paths.

**Both.** Convert native errors to the project error type at the wrapper and nowhere else. No `#ifdef` on platform in component code. Every new abstraction ships with its mock or host implementation.
