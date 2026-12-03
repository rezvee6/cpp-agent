# 03 Types and API design

## What all four agree on

- Fixed-width integers (`uint8_t`, `std::int32_t`) wherever size or layout matters.
- `enum class`, with the underlying type stated where the value is stored or sent.
- Buffers and strings cross interfaces as views, never as pointer plus separately-typed length where a span will do.
- `static_cast` only, never C-style casts. `reinterpret_cast` is rare, isolated and justified.
- Single-argument constructors are `explicit`.
- Constants are `constexpr`, not macros.
- Compile-time checking is preferred to run-time checking: `static_assert`, `constexpr`, concepts where available.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Vocabulary types | ETL: `span`, `optional`, `expected`, `delegate`, `string_view` | Own `iox::` reimplementations, heap- and exception-free | `score::cpp::` backports of C++20 types to C++17, plus `std::optional`, `std::string_view` | `pw::span`, `std::optional`, `std::string_view`, `pw::Function` |
| Callables | `::etl::delegate` (~80) | `function_ref`, fixed-storage `iox::function` | `score::cpp::callback` (~75, fixed capacity) preferred to `std::function` (~50) | `pw::Function` (inline storage), `pw::Callback` (one-shot) |
| Strong types | Wire types `::etl::be_uint32_t` etc. for endianness (~130) | `NewType` policy template; semantic strings | Scoped enums with `k` enumerators; bitmask operator helpers | Dedicated small classes; `pw::bytes` endian helpers |
| `constexpr` | Moderate (~560) | Heavy (~1,080) | Heavy (~1,900) | Pervasive (~7,450); simple constructors marked `constexpr` by rule |
| `[[nodiscard]]` | Occasional (~20) | Via `IOX_NO_DISCARD` | Used on value-returning helpers | Routine (~920) |
| Initialisation | Brace or direct; partial list-init forbidden; value-init avoided | Brace | Brace everywhere, by rule (`int x{3};`) | Google style, `=` permitted |
| `const` placement | East const (`uint8_t const*`), enforced by formatter | West const | West const, enforced by formatter | West const |
| Parameters | `const` on by-value parameters in definitions | Not stated | Inputs, then in/out, then outputs, by rule | Google style |

## Where they differ

**Reimplement, backport or adopt.** Each codebase needs `optional`/`expected`/`span` semantics without the parts of the standard library it cannot use. OpenBSW adopts a third-party library (ETL). iceoryx writes its own. S-CORE backports the standard's own designs to C++17 under `score::cpp`. Pigweed uses the `std::` versions where they do not allocate and wraps the rest. The lesson for a new component is the same in all four: use the project's vocabulary type, never introduce a second one.

**Callables.** All four avoid `std::function` because it may allocate. The replacements differ in name only: non-owning reference (`function_ref`, `delegate`) for callbacks that outlive nothing, and fixed-inline-storage owners where the callable must be stored.

**Endianness.** OpenBSW encodes byte order in the type (`be_uint16_t`), so a protocol struct cannot be read with the wrong order. Pigweed uses explicit conversion helpers on byte spans. Both avoid casting a buffer to a host-order struct.

**East or west const** is a pure style split. It is formatter-enforced in OpenBSW and S-CORE, so pick the profile and let the tool decide.

## Where to look

- `openbsw/doc/dev/guidelines/conventions/initialization.rst`: the reasoning for brace initialisation and against partial initialisation.
- `iceoryx/iceoryx_hoofs/design/include/iox/newtype.hpp`: strong types by policy composition.
- `iceoryx/iceoryx_hoofs/vocabulary/include/iox/expected.hpp`.
- `score-baselibs/score/language/futurecpp`: the backport library.
- `score-baselibs/docs/cpp-style-guide.md`, sections "Naming" and "Idioms".
- `pigweed/docs/sphinx/embedded_cpp_guide.rst`: `constexpr` functions and variables, and their code-size trade-off.
- `pigweed/pw_function`, `pigweed/pw_span`, `pigweed/pw_bytes`.

## Rule

**MCU profile.** Use `::etl::` vocabulary types with the leading `::`. Write east const. Brace-initialise built-in types. Model wire formats with endian-typed fields. Write unsigned literals with a `U` suffix. Store callbacks as `::etl::delegate`.

**POSIX profile.** Use `score::cpp::` backports instead of any C++20 `std::` type, and `std::` for C++17 types. Write west const. Brace-initialise everything. Order parameters inputs, in/out, outputs. Use `score::cpp::callback` instead of `std::function`.

**Both.** Fixed-width integers. `enum class` with a stated underlying type. `explicit` single-argument constructors. `constexpr` for every constant and for simple constructors. `static_cast` only. `[[nodiscard]]` on any function whose result must not be dropped. Prefer a `static_assert` to a run-time check.
