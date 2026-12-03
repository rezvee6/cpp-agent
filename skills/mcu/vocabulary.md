# Vocabulary: roles and their bindings

The rules of this profile are written in terms of roles. A role is a job that some type, macro or framework service does in every codebase of this kind. The names differ between codebases; the job does not.

Before writing code, establish the binding of each role in the target codebase. If the codebase has nothing for a role, say so and propose the smallest addition.

| Role | What it does | In the skeleton | Eclipse OpenBSW | Pigweed |
|---|---|---|---|---|
| Fixed array | Array with value semantics | `::etl::array<T, N>` | `::etl::array<T, N>` | `std::array<T, N>` |
| Fixed-capacity vector | Variable length up to a compile-time maximum | `::etl::vector<T, N>` | `::etl::vector<T, N>` | `pw::Vector<T, N>` |
| Span | Non-owning view of contiguous storage | `::etl::span<T>` | `::etl::span<T>` | `pw::span<T>`, `pw::ByteSpan` |
| Expected | A value or an error | `::etl::expected<T, E>` | `::etl::expected<T, E>`, or a return-code enum | `pw::Result<T>` |
| Status | Success or an error, no value | A module `enum class` | A module return-code enum | `pw::Status` |
| Optional | A value that may be absent | `::etl::optional<T>` | `::etl::optional<T>` | `std::optional<T>` |
| Stored callback | Callable without allocation | `::etl::delegate<Sig>` | `::etl::delegate<Sig>` | `pw::Function<Sig>` |
| Wire integer | Integer with a fixed byte order | `::etl::be_uint16_t`, `::etl::be_uint32_t` | Same | Endian helpers in `pw_bytes` |
| Assert | Stop on a programming error | `ETL_ASSERT(cond, ETL_ERROR_GENERIC("text"))` | Same | `PW_CHECK(cond)`, `PW_ASSERT(cond)` |
| Assert handler | What a failed assert does | `platform::installAssertHandler()` (aborts on the host) | Project hook; resets the controller | `pw_assert` back end |
| Task context | Where a component's code runs | `::async::ContextType` | Same | A dispatcher or thread |
| Post and schedule | Run work on a context, now or periodically | `::async::execute`, `::async::schedule`, `::async::scheduleAtFixedRate` with a caller-owned `::async::TimeoutType` | Same | `pw_async2` tasks and timers |
| Lifecycle | Ordered init, run, shutdown | `::lifecycle::AsyncLifecycleComponent` | Same, driven by a `LifecycleManager` in run levels | Left to the application |
| Interrupt lock | Short critical section against ISRs | `::interrupts::SuspendResumeAllInterruptsScopedLock` | Same | `pw::sync::InterruptSpinLock` |
| Logger | Leveled, printf-style logging per component | `::util::logger::Logger::error(COMPONENT, "fmt", ...)` | Same call shape | `PW_LOG_ERROR("fmt", ...)` |
| BSP interface | The only way to reach hardware | A module-defined `I...` interface | Interface or C++20 concept under `bsp`, implemented per platform | Facade with a back end per target |
| Test time control | Advance time deterministically in tests | `::async::host::advance(ms)` | The framework's test support | Fake clocks and dispatchers |
| Licence header | First lines of every file | Placeholder comment | Eclipse/Apache-2.0 block | Apache-2.0 block |
| Build | Build system | CMake | CMake | Bazel, GN, CMake |

## About the skeleton's bindings

- **ETL is the real thing.** The skeleton fetches the Embedded Template Library and uses it directly, as OpenBSW does. Write `::etl::` with the leading `::`.
- **The framework roles are stand-ins.** `skeleton/vocabulary/` holds small implementations of the async, lifecycle, interrupt-lock, logger and assert-handler roles so the skeleton builds on a PC without a real framework. Their API shape follows Eclipse OpenBSW, so code written against them reads like code written against OpenBSW. The implementations are written for this skeleton and are host-only.
- **Do not ship the stand-ins.** In a real codebase, bind each role to the framework's own type and leave `skeleton/vocabulary/` behind.

## Rules for binding

- **One binding per role.** If the codebase returns error enums everywhere, return an error enum; do not introduce `expected` on your own.
- **Keep the role's semantics when the binding is weaker.** If the framework has no formal lifecycle, still give the component separate `init`, `run` and `shutdown` steps and document who calls them.
- **A missing role is a finding, not a licence.** If there is no interrupt lock abstraction, say that one is needed; do not write to an interrupt-control register from component code.
- **Never bind a role to something that allocates.** `std::function`, `std::vector` and `std::string` are not acceptable bindings in this profile, whatever the codebase happens to include.
