# 04 Classes and interfaces

## What all four agree on

- Constructors do not do fallible work. Anything that can fail happens in a separate, checkable step.
- A class that is not designed as a base is `final`.
- Special member functions are decided deliberately: all five declared, defaulted or deleted together, or none at all.
- Objects whose address is held elsewhere (registered listeners, intrusive-list nodes, anything self-referential) delete copy and move.
- Virtual functions are used where run-time polymorphism is really needed, and not as the default extension mechanism.
- One class per header/source pair.
- `override` on every overriding function.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Fallible construction | Empty constructor body, members set in the initialiser list, then `init()` returning a code (~80 `init()` declarations) | Private constructor; `XBuilder` with `IOX_BUILDER_PARAMETER` fields and `create()` returning `expected` (20 headers) | Static `Create(...)` returning `Result<T>` (~30 factories) | `constexpr` constructors (~1,070); explicit `Init()` where needed |
| Interface destructor | **Protected, non-virtual** (rule CPP-024): nothing is ever deleted through a base pointer, and a virtual destructor costs ROM | Rule of five when a destructor is needed | **Public, virtual**: deletion through an interface pointer must be well defined | Virtual, or protected non-virtual if never destroyed through the base |
| Interface naming | `I` prefix: `ICanTransceiver` | No prefix | No prefix; `Executor`, `ExecutorImpl`, `ExecutorMock` | No prefix |
| Static polymorphism | C++20 concept plus `static_assert` checker macro for BSP interfaces, preferred to virtual for performance | CRTP mixins: `LockInterface<T>`, `FunctionalInterface` | `ObjectSeam<T>` CRTP for test injection | Facades resolved at build time; virtual discouraged unless needed |
| `final` | ~125 uses; the stated default when no subclass exists | Used | ~350 uses | ~600 uses |
| Configuration | Setters avoided; configure through the constructor | Builder sets everything before creation | Factory arguments | Constructor arguments |
| `class` vs `struct` | `class` if there is an invariant, `struct` if members vary independently | Not stated | Struct members drop the trailing underscore | Google style |
| Member order | Not stated | Not stated | Public, protected, private; within each: aliases, constructors, destructor, methods, data | Owners before dependents, so that anything a member references outlives it |

## Where they differ

**The destructor rule is a direct consequence of the heap rule.** With no heap, OpenBSW never deletes through a base pointer, so a protected non-virtual destructor makes the mistake a compile error and saves a vtable slot per class. S-CORE hands out `std::unique_ptr<Interface>`, so the destructor must be virtual. Pigweed states both cases. A skill must pick the rule that matches its memory profile; mixing them produces either undefined behaviour or wasted ROM.

**Three ways to construct something that can fail.** They are equivalent in intent:

```cpp
// A: two-phase (OpenBSW)
Uart uart(config);
if (uart.init() != Uart::ErrorCode::OK) { ... }

// B: factory (S-CORE)
auto uart = Uart::Create(config);
if (!uart.has_value()) { ... }

// C: builder into caller-provided storage (iceoryx)
iox::optional<Uart> uart;
if (UartBuilder().baud_rate(115200U).create(uart).has_error()) { ... }
```

The builder form has one property the others lack: it works without a heap *and* without ever exposing a half-initialised object, because the object lands in an `optional` the caller owns.

**Static or dynamic interfaces.** OpenBSW's BSP layer documents both and prefers concepts for hot paths: the "interface" is a concept, and each implementation is checked with a `static_assert`. Pigweed reaches the same end with facades selected by the build system. Both avoid a virtual call per register access.

## Where to look

- `openbsw/doc/dev/guidelines/conventions/classes.rst`: constructor, destructor (CPP-024, CPP-025), getters and setters, class invariants.
- `openbsw/doc/dev/guidelines/conventions/interfaces.rst`: virtual versus concept-checked static interfaces, with worked examples.
- `iceoryx/iceoryx_hoofs/design/include/iox/builder.hpp` and `iceoryx/iceoryx_hoofs/posix/sync/include/iox/mutex.hpp`: the builder pattern in full.
- `iceoryx/doc/design/move_and_copy_helper.md`: removing duplication between copy/move constructors and assignments.
- `score-baselibs/docs/cpp-style-guide.md`, section "Classes".
- `pigweed/docs/sphinx/style/cpp.rst`, sections "Special member functions", "Conversions", "Member declaration order".
- `pigweed/docs/sphinx/embedded_cpp_guide.rst`, section "Virtual functions".

## Rule

**MCU profile.** Constructor bodies are empty; initialise in the initialiser list. Put fallible setup in `init()` and return a code. Prefix interfaces with `I`; give them a protected non-virtual destructor. Declare every other class `final` with a public non-virtual destructor. For hot-path hardware interfaces, define a concept and check each implementation with a `static_assert`. Avoid setters.

**POSIX profile.** Provide a static `Create()` returning `score::Result<T>` for anything that can fail to construct. Interfaces take the plain name and a public virtual destructor; implementations are `NameImpl`, mocks `NameMock`. Order sections public, protected, private.

**Both.** Mark non-base classes `final`. Declare all five special members or none. Delete copy and move on any type whose address is stored elsewhere. Use `override`. Declare members so that owners precede dependents.
