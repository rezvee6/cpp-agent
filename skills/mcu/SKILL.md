---
name: mcu-cpp-component
description: Write or review C++17 components for a microcontroller running an RTOS or bare metal, with no heap (the MCU profile). Use when creating a new class, module, diagnostic job or test for embedded or automotive microcontroller firmware, or when checking such code against the profile. Do not use for code that runs in a Linux or QNX process.
---

# MCU profile: writing C++17 components

These instructions apply to code that runs on a microcontroller: no heap, no exceptions, no RTTI, interrupts, and a reset as the only recovery from a fault. They are distilled from Eclipse OpenBSW (primary) and Pigweed (interrupt safety, `constexpr`, lock annotations). The evidence and reasoning behind each rule is in `../../patterns/`.

Paths in this skill are relative to this folder.

## Before writing anything

1. Read `vocabulary.md`. The rules below name *roles* (fixed-capacity containers, expected, assert, task context, lifecycle, interrupt lock, logger). Find out which concrete type the target codebase uses for each and use that. Never introduce a second type for a role that already has one.
2. Open the skeleton. `skeleton/` is a complete module that builds with `-fno-exceptions -fno-rtti`, passes its tests under sanitizers, is proven free of heap references by a check on the built library, and is clean under the shipped `clang-format` and `clang-tidy` configurations. Copy its shape, not its domain.
3. If the target codebase has a written style guide or an agent instruction file, it overrides the naming and layout rules here. The semantic rules still apply.

## Rules that are never broken

1. **No heap.** No `new`, `delete`, `malloc`, and no standard container or type that allocates (`std::vector`, `std::string`, `std::function`, `std::shared_ptr`). Every object has static or automatic storage. Placement new only into storage you declared.
2. **No exceptions, no RTTI.** Never `throw`, `catch`, `dynamic_cast` or `typeid`. The target build disables them.
3. **Every capacity is a named constant.** A container that can fill up reports it; nothing grows.
4. **Constructors only store.** Member initialiser list, then at most the call that registers the transition context. Anything that can fail or touch hardware happens in a lifecycle transition.
5. **Recoverable failure goes in the return type**, as an error enum or an expected. Check it where it is produced. Discard only with an explicit `(void)`.
6. **Programming errors assert.** Never assert on anything that arrives from outside the controller: bus messages, diagnostic requests, stored data.
7. **Interfaces have a protected non-virtual destructor; every other class is `final`.** Nothing is ever destroyed through a base pointer.
8. **One component, one context.** State which context a class runs on. Reach another context by posting to it, never by calling across.
9. **An ISR does the minimum.** A function callable from an interrupt says so in its name or comment, and does not block, lock, allocate or log. The task side reads shared data inside a short interrupt lock.
10. **Hardware is reached only through a BSP interface**, so the module builds and runs on the host.
11. **Every interface ships with its mock**, in the module's `mock/` folder.
12. **The tools decide.** Format with `clang-format`; build with warnings as errors; run `clang-tidy`; run the no-heap check. A suppression names one check, covers one line, and says why.

## Workflow for a new module

1. **Decide the context** the component runs on and what it shares with interrupts, if anything.
2. **List the failures.** Recoverable (an enumerator), programming error (an assert), or hardware fault that needs a degraded state. Write the enums first.
3. **Write the interfaces** it needs from the BSP and offers to others: `I` prefix, pure virtual, protected non-virtual destructor, ISR safety stated.
4. **Write the configuration** as a plain struct with a `constexpr` validity function, so each instance is checked by `static_assert`.
5. **Write the class**: `final`, derived from the lifecycle base, members prefixed with an underscore.
6. **Write the mocks**, then the tests, driving time through the scheduler's test control.
7. **Run the gates** in this order and fix what they report: format, build with warnings as errors, tests, tests under sanitizers, no-heap check, `clang-tidy`.

## References

Read the one that matches what you are doing. Do not load them all.

| When you are | Read |
|---|---|
| Deciding how a function reports failure, or adding a log line | `references/errors-and-logging.md` |
| Choosing a container, buffer type or constant, or sizing something | `references/memory-and-types.md` |
| Declaring a class, interface or configuration struct | `references/classes.md` |
| Adding periodic work, an interrupt handler, or start-up and shutdown behaviour | `references/contexts-and-interrupts.md` |
| Touching hardware, a bus, or a diagnostic service | `references/hardware-and-diagnostics.md` |
| Writing or reviewing tests | `references/testing.md` |
| Naming something, laying out a module, or handling a tool finding | `references/naming-and-tooling.md` |

## Definition of done

- [ ] No allocation, exception or RTTI anywhere; the no-heap check passes on the built library.
- [ ] Every capacity and threshold is a named constant; every configuration instance has a `static_assert`.
- [ ] Constructor bodies are empty apart from setting the transition context.
- [ ] Every transition ends in `transitionDone()`; everything started in `run` is stopped in `shutdown`.
- [ ] Class comment states the context it runs on and whether anything is ISR safe.
- [ ] Every result is checked or explicitly discarded.
- [ ] Mock exists for every new interface, in `mock/`.
- [ ] Tests cover success, each failure, each state transition, and each assert (death test).
- [ ] `clang-format` reports no changes; build is warning-free; tests pass under ASan and UBSan; `clang-tidy` is clean.
