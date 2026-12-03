# 11 Tooling and static analysis

Rules that a tool can check should live in the tool. This category lists what each codebase enforces mechanically, so a skill can say "run these and fix what they report" instead of restating the rules in prose.

## What all four agree on

- `clang-format` decides all layout. Nobody formats by hand, and the configuration is in the repository root.
- `clang-tidy` runs in CI with a checked-in configuration.
- Warnings are errors.
- A suppression is local (one line or one small block), names the specific check, and carries a written justification.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Build | CMake with presets; Bazel files also present | CMake; Bazel | Bazel 8 (bzlmod) | Bazel, GN, CMake |
| Warnings | `-Wall -Wvla -Woverloaded-virtual -Werror` | `-W -Wall -Wextra -Wuninitialized -Wpedantic -Wstrict-aliasing -Wcast-align -Wconversion`, `-Werror` | Three cumulative levels (`minimal`, `strict`, `all_wall`) plus a separate `warnings_as_errors` switch | `-Wall -Wextra -Wimplicit-fallthrough -Wundef` and more |
| Target flags | `-fno-exceptions -fno-rtti -fno-threadsafe-statics` | Not applicable | No exceptions; no RTTI unless needed | No exceptions in core |
| clang-tidy groups | `cert-*`, `clang-analyzer-*`, `bugprone-*`, `llvm-*`, selected `cppcoreguidelines` | `readability-*`, `clang-analyzer-*`, `cert-*`, `bugprone-*`, `cppcoreguidelines-*`, `concurrency-*`, `performance-*`, `hicpp-*` | Shared baseline: `clang-analyzer-*`, `cert-*`, `cppcoreguidelines-*`, `bugprone-*`, `misc-*`, `performance-*`, `readability-*`, `modernize-*`; analyzer findings are errors | Checked-in configuration |
| Function limits | None set | 200 lines, 200 statements, 10 branches, 4 parameters | Not set in the baseline | None set |
| Coding standard | CERT via clang-tidy | AUTOSAR C++14, SEI CERT C++, MISRA C++ 2008, checked with a commercial analyser | MISRA C++:2023, with recorded deviations | Google style plus its embedded guide |
| Sanitizers | Not surveyed | Address, leak, undefined and thread sanitizer build options | ASan+UBSan+LSan as the recommended CI default; TSan+UBSan separately | ASan, MSan, TSan, UBSan configurations |
| Scope in CI | Changed files on pull requests, full scan on main; full scan if any `.clang-tidy` changes | Diff scans listed in a file | Per-package overrides allowed | `pw presubmit` |
| Dependency control | Third-party guideline; vendored code excluded from clang-tidy by header filter | Allow-list of permitted headers checked in CI | Allowed Rust crates listed centrally; C++ third-party under `third_party/` | Permitted-headers list in the style guide |
| Other gates | Coverage reported | Coverage scan; copyright header | Copyright header check with auto-fix; format check as a test target | Presubmit covers format, build, tests |

## Suppression styles

Each project has a fixed form, and each requires a reason.

| Project | Form |
|---|---|
| iceoryx | `// NOLINTJUSTIFICATION <why it is needed and why it is safe>` followed by `// NOLINTNEXTLINE(check-name)`; `NOLINTBEGIN/END` for the smallest possible range. `concurrency-mt-unsafe` may never be suppressed. |
| S-CORE | `// NOLINTNEXTLINE(check-name): reason` (~480), and for the commercial analyser a comment explaining the deviation above a `// coverity[rule_id]` line (~2,650). Project-wide deviations are recorded once in `coding-standards.yaml` with rule, scope, a unique code identifier and justification. |
| OpenBSW | After fixing a check in a module, enable it in a `.clang-tidy` fragment under that module's `include` and `src` with `InheritParentConfig: true`, so enforcement ratchets up module by module. |
| Pigweed | `PW_MODIFY_DIAGNOSTICS_PUSH` / `POP` around the affected region for compiler warnings (~70 uses). |

## Where they differ

**How strict the baseline is.** iceoryx turns on nearly every clang-tidy group and sets function-size limits. OpenBSW's configuration is deliberately narrower and its comments list the groups it plans to re-enable; the per-module ratchet is how it gets there. S-CORE publishes one conservative baseline for all its modules and lets each tighten it.

**S-CORE's deviation record** is the practice most worth copying into a safety project. A rule that the architecture violates on purpose (for example, terminating the process is the safe state, against the MISRA rule on program-terminating functions) is written down once with its scope and justification, and code refers to it by identifier. Individual call sites do not each re-argue it.

**iceoryx's header allow-list** makes "keep standard-library use to a minimum" enforceable: a new `#include` of a standard header fails CI until it is added to the list and agreed.

## Where to look

- `openbsw/.clang-tidy`, `openbsw/doc/dev/guidelines/practices.rst`, `openbsw/cmake/toolchains/ArmNoneEabi-common.cmake`.
- `iceoryx/.clang-tidy`, `iceoryx/CONTRIBUTING.md` (sections "clang-tidy suppressions" and "Static code analysis").
- `score-cpp-policies/clang_tidy/.clang-tidy`, `score-cpp-policies/docs/warnings.md`, `score-cpp-policies/sanitizers`.
- `score-communication/coding-standards.yaml`.
- `pigweed/docs/sphinx/embedded_cpp_guide.rst`, section "Compiler warnings"; `pigweed/.clang-tidy`.

## Rule

**Both profiles.**

1. Run `clang-format` on every changed file before anything else. Do not hand-format.
2. Build with the project's warning flags and `-Werror`. Fix warnings by changing the code.
3. Run `clang-tidy` with the checked-in configuration on every changed translation unit and on the consumers of every changed header.
4. Suppress only with the project's form: the specific check name, the smallest scope, and a sentence saying why the construct is needed and why it is safe.
5. Never suppress a thread-safety diagnostic.
6. Do not add a dependency or a new standard header family without checking it is permitted.

**MCU profile adds:** confirm the target build has `-fno-exceptions -fno-rtti`; no VLAs.

**POSIX profile adds:** run the tests under ASan+UBSan+LSan, and under TSan for anything with threads. Record architectural deviations once, centrally.
