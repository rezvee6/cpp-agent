# cpp-agent

A pattern catalogue for teaching coding agents to write embedded C++ the way the best open codebases do.

Patterns extracted from four open-source embedded/automotive C++ codebases, organised by category. Each category file compares the four side by side, states what they agree on, and ends with a rule for each of two profiles: the **MCU profile** for microcontroller code and the **POSIX profile** for Linux or QNX code.

This is the evidence base for a C++ authoring skill. It is not yet the skill itself: pick a profile, then the per-category "Rule" blocks become the skill's instructions.

## Repository layout

```
README.md                  this index: sources, categories, the two profiles
patterns/                  the evidence: one file per category, 01 to 12
skills/
  mcu/                     the MCU-profile skill (microcontroller, no heap)
  posix/                   the POSIX-profile skill (Linux or QNX process)
```

Each skill folder has the same four parts:

| Part | Purpose |
|---|---|
| `SKILL.md` | The instructions an agent loads first: the rules that are never broken, a workflow, a definition of done |
| `vocabulary.md` | The roles the rules are written in (result type, span, logger, task context ...) and how to bind them to a real codebase |
| `references/` | Detailed rules by topic, loaded on demand |
| `skeleton/` | A complete small component that builds, passes its tests, and is clean under its own formatter and linter configuration |

`patterns/` is for people: it records what each source does and why. Every category file has the same shape: what all four agree on, a side-by-side table, where they differ and why, where to look in the source, and a rule for the MCU profile and for the POSIX profile.

`skills/` is for agents: each skill is the rules of one profile in the form an agent follows, with a worked example.

## Status

| Piece | State |
|---|---|
| Pattern catalogue, all four sources, twelve categories | Done; every cited source path checked against the snapshots below |
| POSIX skill: instructions, vocabulary mapping, references | First version |
| POSIX skeleton (`skills/posix/skeleton`) | Builds with GCC 13 and Clang 18 with warnings as errors; 22 tests pass, also under AddressSanitizer and UndefinedBehaviorSanitizer; clean under its `clang-format` and `clang-tidy` configurations |
| MCU skill: instructions, vocabulary mapping, references | First version |
| MCU skeleton (`skills/mcu/skeleton`) | Builds with GCC 13 and Clang 18 with warnings as errors and with `-fno-exceptions -fno-rtti` on production code; 19 unit tests pass, also under sanitizers; the built libraries are checked to contain no heap, exception or RTTI references; clean under its `clang-format` and `clang-tidy` configurations. Host build only: no target toolchain or board |
| Holdout test of either skill | Not started |
| Licence | Apache-2.0, see `LICENSE` |

Neither skill has yet been tested by having an agent write a component with it. Until the holdout tests exist, treat both as drafts.

## Sources

| Short name | Repositories | Snapshot | Target | Licence |
|---|---|---|---|---|
| OpenBSW | `eclipse-openbsw/openbsw` | `4b415e7`, 2026-12-01 | Microcontrollers (S32K, POSIX sim), FreeRTOS/ThreadX | Apache-2.0 |
| iceoryx | `eclipse-iceoryx/iceoryx` (classic) | `9f9fb0d`, 2026-08-18 | POSIX: Linux, QNX | Apache-2.0 |
| S-CORE | `eclipse-score/baselibs` `80eeb0e`, `communication` `1b3f77a`, `score_cpp_policies` `9810c93` | 2026-12-02, 2026-12-02, 2026-11-24 | High-performance ECUs: Linux, QNX 8 | Apache-2.0 |
| Pigweed | `google/pigweed` | `2ce0a1a`, 2026-12-02 | Microcontrollers, any RTOS or bare metal | Apache-2.0 |

All four build as C++17. OpenBSW's root `CMakeLists.txt` defaults to C++17 and its module spec allows C++20/23; it uses C++20 concepts when the compiler has them. Pigweed requires code to compile as C++17 and permits C++20 features that degrade cleanly.

## Categories

| # | File | Covers |
|---|---|---|
| 01 | [Memory and ownership](patterns/01-memory-and-ownership.md) | Heap policy, fixed-capacity containers, allocators, lifetime |
| 02 | [Error handling](patterns/02-error-handling.md) | Result types, contracts, fatal errors, exceptions |
| 03 | [Types and API design](patterns/03-types-and-api-design.md) | Spans, strong types, enums, `constexpr`, `[[nodiscard]]`, casts |
| 04 | [Classes and interfaces](patterns/04-classes-and-interfaces.md) | Construction, destructors, special members, polymorphism |
| 05 | [Concurrency and interrupts](patterns/05-concurrency-and-interrupts.md) | Locks, atomics, ISR safety, lock-free structures |
| 06 | [Lifecycle and execution](patterns/06-lifecycle-and-execution.md) | Startup/shutdown, task contexts, async models |
| 07 | [Platform abstraction](patterns/07-platform-abstraction.md) | OS wrappers, BSP interfaces, facades, test seams |
| 08 | [Communication and diagnostics](patterns/08-communication-and-diagnostics.md) | UDS/DID jobs, IPC, RPC, byte handling |
| 09 | [Logging](patterns/09-logging.md) | Logger APIs, levels, what to log |
| 10 | [Testing](patterns/10-testing.md) | Frameworks, naming, mocks, death tests |
| 11 | [Tooling and static analysis](patterns/11-tooling-and-static-analysis.md) | Warnings, clang-tidy, sanitizers, suppressions |
| 12 | [Naming and layout](patterns/12-naming-and-layout.md) | Identifiers, files, formatting, module structure |

## The two profiles

The four codebases split cleanly into two families. Their rules contradict each other across families (heap policy, destructor rule, naming), so they cannot be blended into one rule set. Every category file therefore ends with two rules, one per profile.

### Which profile to use

Choose by what the platform underneath your component provides, not by how abstract the component is.

| You are writing | Use |
|---|---|
| A component for a microcontroller: RTOS or bare metal, no heap, interrupts, direct access to buses and peripherals | **MCU profile** |
| A component for an application processor running Linux or QNX: processes, memory protection, a heap | **POSIX profile** |

A quick test: if there is no operating system to clean up after a failed process and no heap to allocate from, it is the MCU profile. If the component runs as, or inside, a POSIX process, it is the POSIX profile.

Both profiles cover low-level and high-level code. The MCU profile includes application-level work such as UDS diagnostics and component lifecycle; the POSIX profile includes shared-memory allocators and lock-free queues. The MCU profile sits closer to the hardware in the vehicle stack, but the dividing line is the execution environment.

Never mix the two in one component. A system with both sides (an MCU talking to a SoC) uses each profile on its own side of the link.

### What each profile contains

| | MCU profile | POSIX profile |
|---|---|---|
| Target | Microcontroller, RTOS or bare metal | SoC running Linux or QNX |
| Primary source | OpenBSW | S-CORE |
| Secondary source | Pigweed (ISR rules, `constexpr`, lock annotations) | iceoryx (shared memory, lock-free, POSIX call wrappers) |
| Heap | Forbidden; placement new into static storage only | Allowed through injected memory resources; forbidden inside shared memory |
| Recoverable errors | Return-code enum, `::etl::expected` | `score::Result<T>`, `score::cpp::expected<T, E>` |
| Contract violation | Assert macro, MCU reset via hook | Terminate the process (fail-silent) |
| Fallible construction | Empty constructor plus `init()` | Static `Create()` factory |
| Interface destructor | Protected, non-virtual | Public, virtual |
| Concurrency | One task context per component; work posted between contexts | Threads, mutexes, stop tokens |
| Naming | `lowerCamelCase` functions, `_member` | `PascalCase` functions, `member_` |
| Build | CMake | Bazel |

Pigweed and iceoryx each have their own naming style. Use them as sources for specific techniques, not for style.

## How the numbers were produced

Counts are `grep` counts over production code (tests, mocks and vendored third-party code excluded) at the snapshots above. Treat them as orders of magnitude that show which constructs a codebase actually relies on, not as exact figures.

## Things to know before building on this

- Three of the four already ship instructions written for coding agents: `openbsw/AGENTS.md`, `score-baselibs/AGENTS.md` with `score-baselibs/docs/cpp-style-guide.md`, and `pigweed/AGENTS.md` with `pigweed/.agents/agents/cpp_reviewer.md`. They are the closest existing examples of the target artefact and worth reading in full.
- Written rules and code disagree in places. iceoryx's guide still names `IOX_EXPECTS`/`IOX_ENSURES` while the code has moved to `IOX_ENFORCE`/`IOX_ASSERT`/`IOX_PANIC`. S-CORE's style guide warns that some neighbouring files predate it. Where they disagree, this catalogue follows the code and says so.
- iceoryx classic is being wound down in favour of iceoryx2. Its code remains a good exemplar; do not expect it to track newer practice.
- S-CORE releases carry a not-for-production disclaimer. The process is aimed at ASIL-B; the safety case is unfinished.
- The patterns here are ideas and are free to reuse. Any code copied verbatim from these repositories carries Apache-2.0 obligations (licence text and notices). The snippets in this catalogue are written fresh for illustration.

## Licence

Everything in this repository is licensed under the Apache License, Version 2.0. See [LICENSE](LICENSE).

- The skeleton sources begin with a placeholder comment instead of a licence header. That is deliberate: when you copy a skeleton into another codebase, replace the placeholder with that codebase's own header.
- The skeletons download the Embedded Template Library (MIT) and GoogleTest (BSD-3-Clause) at build time. Neither is included in this repository.
- The four source projects are Apache-2.0 as well. No code from them is included here; the stand-in framework headers in `skills/mcu/skeleton/vocabulary` follow the API shape of Eclipse OpenBSW and are written independently.
