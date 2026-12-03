# 02 Error handling

## What all four agree on

- No exceptions. Disabled by compiler flag on targets (`-fno-exceptions`), or treated as abort.
- Three tiers, kept strictly separate:
  1. **Expected failure** (resource busy, value absent, bad input): returned to the caller in the return type.
  2. **Contract violation** (programmer error: null where non-null was required, index out of range): asserted, never returned.
  3. **Unrecoverable fault**: a single central handler that halts, resets or terminates.
- An absent value is not an error. Use an optional type, not an error code, when "nothing there" is normal.
- Error codes are scoped enums owned by the module that produces them.
- Never assert on something an external party controls (network data, stored data, user input).

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Recoverable errors | Module-scoped return-code enums (`ErrorCode`, ~650 uses); `::etl::expected` appearing in newer code (~25) | `iox::expected<T, E>` (~570), `iox::optional<T>` (~350) | `score::Result<T>` (~940) and `score::cpp::expected<T, E>` / `expected_blank<E>` (~1,650) | `pw::Status` (canonical codes), `pw::Result<T>` (~1,340), `StatusWithSize` (~780) |
| Error type | Plain enum per class | Enum per class, often nested in a builder | `score::result::Error`: code + error domain + optional message | One shared status-code set for everything |
| Propagation | Explicit `if` on the return value | `.has_error()`, `.and_then()`, `.or_else()` | `.has_value()`, `MakeUnexpected(code)` | `PW_TRY(expr)`, `PW_TRY_ASSIGN(lhs, expr)` (~570) |
| Contracts | `ETL_ASSERT` (~135) | `IOX_ENFORCE`, `IOX_ASSERT` | `SCORE_LANGUAGE_FUTURECPP_PRECONDITION*`, `..._ASSERT*` (~800) | `PW_CHECK*`, `PW_ASSERT`, `PW_DASSERT` (~1,900) |
| Fatal | Global hook resets the MCU; endless loop allowed in dev builds | `IOX_PANIC`, `IOX_REPORT_FATAL` to a pluggable handler | `std::terminate` (~535 direct uses); process exit is the agreed safe state | `PW_CRASH`, handled by the `pw_assert` backend |
| `noexcept` | Rare (~40); exceptions are off, so it is not written | On every function (~5,080) | On nearly every function (~8,300) | Selective (~1,240), mostly move operations |
| Ignored results | `(void)` cast, explicit (~650) | `IOX_NO_DISCARD`, `[[nodiscard]]` | `[[nodiscard]]`, static analysis | `[[nodiscard]]` (~920); `.IgnoreError()` to discard a status deliberately |

## Where they differ

**One shared status type or one enum per module?** Pigweed uses a single canonical code set (`OK`, `NOT_FOUND`, `INVALID_ARGUMENT`, ...) everywhere, which makes propagation trivial and loses detail. iceoryx and OpenBSW define an enum per class, which is precise and forces translation at every boundary. S-CORE sits between: one `Error` class carrying a code plus a domain, so codes from different modules stay distinct in one type.

**Writing `noexcept`.** iceoryx and S-CORE compile with exceptions technically enabled on POSIX, so `noexcept` on every function turns any stray throw into an immediate terminate. OpenBSW compiles with `-fno-exceptions`, so the keyword adds nothing and is omitted.

**How fatal is fatal?** On an MCU the answer is a reset. On a POSIX process it is termination, and S-CORE records a formal MISRA deviation for it: the system is fail-silent, so terminating is the safe state.

**Constructors that can fail.** Nobody throws. OpenBSW keeps constructors empty and adds `init()` returning a code. iceoryx makes the constructor private and builds through a builder whose `create()` returns `expected`. S-CORE uses static `Create()` factories returning `Result<T>`. See [04](04-classes-and-interfaces.md).

## Illustration

MCU profile shape:

```cpp
enum class ReadError : uint8_t { BUSY, OUT_OF_RANGE };

::etl::expected<uint16_t, ReadError> readSensor(uint8_t const channel)
{
    if (channel >= CHANNEL_COUNT) { return ::etl::unexpected<ReadError>(ReadError::OUT_OF_RANGE); }
    ...
}
```

POSIX profile shape:

```cpp
score::Result<std::uint16_t> ReadSensor(const std::uint8_t channel) noexcept
{
    if (channel >= kChannelCount) { return score::MakeUnexpected(SensorErrc::kOutOfRange); }
    ...
}
```

## Where to look

- `iceoryx/doc/design/error-handling.md`: the clearest written rationale for banning exceptions and for the three tiers.
- `iceoryx/doc/design/error_reporting.md`: the newer reporting API with a pluggable backend.
- `score-baselibs/score/result/result.h` and `score-baselibs/score/result/error.h`: `Result`, `Error`, error domains.
- `score-communication/coding-standards.yaml`: the recorded deviation that makes termination the safe state.
- `pigweed/docs/sphinx/style/cpp.rst`, section "Error handling", including when *not* to assert.
- `pigweed/pw_status`, `pigweed/pw_result`, `pigweed/pw_assert`.
- `openbsw/doc/dev/guidelines/conventions/classes.rst`, section "Constructor": why errors are not stored in members.

## Rule

**MCU profile.** Return a module-scoped `enum class` for operations that can fail, or `::etl::expected<T, E>` when there is also a value. Check the result on the line that produced it. Discard a result only with an explicit `(void)` cast. Use `ETL_ASSERT` for contract violations only. Do not write `noexcept`.

**POSIX profile.** Return `score::Result<T>` (or `score::cpp::expected<T, E>` for OS-level errors). Mark every function `noexcept`. Check preconditions with the precondition macros; they terminate. Never catch, never throw.

**Both.** Decide for each failure which tier it is before writing code. Never assert on external input. Use an optional for "absent". Log once, at the point the error is first known to be an error.
