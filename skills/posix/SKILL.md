---
name: posix-cpp-component
description: Write or review C++17 components for an application processor running Linux or QNX (the POSIX profile). Use when creating a new class, module or test for a POSIX process in an embedded or automotive codebase, or when checking such code against the profile. Do not use for microcontroller code.
---

# POSIX profile: writing C++17 components

These instructions apply to code that runs as, or inside, a POSIX process on Linux or QNX. They are distilled from Eclipse S-CORE (primary) and Eclipse iceoryx (shared memory, lock-free, POSIX wrappers). The evidence and reasoning behind each rule is in `../../patterns/`.

Paths in this skill are relative to this folder.

## Before writing anything

1. Read `vocabulary.md`. The rules below name *roles* (Result, Span, Precondition, Logger, OS abstraction). Find out which concrete type the target codebase uses for each role and use that. Never introduce a second type for a role that already has one.
2. Open the skeleton. `skeleton/` is a complete component that builds, passes its tests under sanitizers, and is clean under the shipped `clang-format` and `clang-tidy` configurations. Copy its shape, not its domain.
3. If the target codebase has a written style guide or an agent instruction file, it overrides the naming and layout rules here. The semantic rules still apply.

## Rules that are never broken

1. **No exceptions.** Never `throw`, never `catch`. Mark every function `noexcept`.
2. **Recoverable failure goes in the return type.** Return a Result. Check it on the line where it is produced. Never store an error in a member for later retrieval.
3. **Contract violations terminate.** Check with the Precondition role. Never use it on anything an external party controls (file content, network data, configuration): validate that and return an error.
4. **Constructors cannot fail.** Anything that can fail is done in a static `Create()` that returns `Result<T>`; the constructor is private and only stores what `Create()` has validated.
5. **No hidden allocation.** After start-up, a component allocates only through a memory resource it was given. Fixed capacities are named constants.
6. **Dependencies are passed in.** Take collaborators by reference in `Create()`. Document that they must outlive the object. Store them as non-null pointers.
7. **The OS is reached only through the OS abstraction.** No POSIX header in component code. Native errors are converted to the project's error type inside the abstraction and nowhere else.
8. **Thread safety is stated on every class.** If nothing is stated, the class is not thread safe.
9. **Log an error once,** where it first becomes an error for the caller. Layers above forward it silently.
10. **Every interface ships with its mock**, and every public function has tests for its success and for each failure it can return.
11. **The tools decide.** Format with `clang-format`; build with warnings as errors; run `clang-tidy`. Do not hand-format and do not weaken a flag to make code pass.
12. **A suppression names one check, covers one line, and says why** the construct is needed and why it is safe.

## Workflow for a new component

1. **List the failures.** For each thing that can go wrong, decide: recoverable (an enumerator in the module's error enum), contract violation (a precondition), or fatal. Write the error enum first.
2. **Write the interfaces** the component depends on and offers. Plain name, public virtual destructor, pure virtual `noexcept` methods returning Results, Doxygen on every method.
3. **Write the mock** for each interface, beside it.
4. **Write the class**: `final`, `Create()` factory, private constructor, members with a trailing underscore.
5. **Write the tests** beside the class, in Given / When / Then form. One behaviour per test.
6. **Run the gates** in this order and fix what they report: format, build with warnings as errors, tests, tests under sanitizers, `clang-tidy`.

## References

Read the one that matches what you are doing. Do not load them all.

| When you are | Read |
|---|---|
| Deciding how a function reports failure, or adding a log line | `references/errors-and-logging.md` |
| Choosing a container, buffer type, or parameter type | `references/memory-and-types.md` |
| Declaring a class, interface or factory | `references/classes.md` |
| Adding a thread, lock, timer or shutdown path | `references/concurrency-and-lifecycle.md` |
| Calling the OS, or sending data to another process | `references/platform-and-ipc.md` |
| Writing or reviewing tests | `references/testing.md` |
| Naming something, laying out files, or handling a tool finding | `references/naming-and-tooling.md` |

## Definition of done

- [ ] Every function is `noexcept`; nothing throws or catches.
- [ ] Every fallible operation returns a Result and every Result is checked.
- [ ] No raw POSIX call outside the OS abstraction.
- [ ] Class comment states thread safety; every stored reference has its lifetime documented.
- [ ] Mock exists for every new interface.
- [ ] Tests cover success, each error return, and each precondition (death test).
- [ ] `clang-format` reports no changes; build is warning-free; tests pass under ASan and UBSan; `clang-tidy` is clean.
- [ ] Every suppression has a specific check name and a justification.
