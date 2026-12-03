# Naming and tooling

If the target codebase has its own written style guide, follow it instead of the naming table. Do not use neighbouring files as the reference when a guide exists; some will predate it.

## Names

| Thing | Style | Example |
|---|---|---|
| Type, alias, enum | `PascalCase`; acronyms are not all caps | `ThermalMonitor`, `XmlReader` |
| Function, method | `PascalCase`, an imperative verb | `Poll()`, `MakeError()` |
| Variable, parameter | `snake_case`, a noun | `bytes_read` |
| Private or protected member | `snake_case_` | `state_` |
| Public struct member | `snake_case` | `warning_threshold` |
| Constant with static storage, enumerator | `kPascalCase` | `kMaxPathLength`, `kCritical` |
| Namespace | `snake_case` | `example::thermal` |
| Macro (last resort) | `UPPER_CASE` with a project prefix | `EXAMPLE_PRECONDITION` |
| Interface / implementation / mock | `Name` / `NameImpl` or a specific name / `NameMock` | `File`, `FileImpl`, `FileMock` |
| File | `snake_case`, named after the class | `thermal_monitor.h` |
| Template type parameter | `PascalCase` | `T`, `Code` |

Do not abbreviate by dropping letters (`error_count`, not `err_cnt`). Methods on vocabulary types that mirror the standard library keep its spelling.

## Files

- One class per `.h`/`.cpp` pair. Source, test and mock sit together in the module folder.
- First line: the project's licence header. Then the include guard, derived from the path: `thermal/thermal_monitor.h` becomes `THERMAL_THERMAL_MONITOR_H`. No `#pragma once`.
- Include order: the file's own header, then project headers in quotes, then external and system headers in angle brackets, then standard headers. Blank line between groups.
- Helpers used by one `.cpp` go in an anonymous namespace in that file.
- `const` on the left: `const char* path`.

## Comments

- `///` Doxygen on every public declaration, with `@brief` when more than a line, and `@param`/`@return` when not obvious.
- For any API, state where it applies: ownership transfer, whether an argument may be null, how long a retained reference must live, thread safety, and whether it may block.
- `//` inside functions, to say why, not what.
- No separator lines, no commented-out code.

## The gates

Run in this order. Commands for the skeleton are in `skeleton/README.md`.

1. **Format.** `clang-format -i` on every changed file. Never format by hand. Configuration: `skeleton/.clang-format`.
2. **Build.** All warnings on, warnings as errors. Fix the code, not the flags.
3. **Test.** Normal build, then under sanitizers.
4. **Lint.** `clang-tidy` on every changed `.cpp` and on a `.cpp` that includes each changed header. Configuration: `skeleton/.clang-tidy`, which also enforces the naming table.

## Suppressing a finding

First try to change the code so the finding goes away. If the construct is really needed:

```cpp
// NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic): from_chars takes a pointer range; in bounds
const char* const end{text.data() + text.size()};
```

- Name the specific check. Never a bare `NOLINT`.
- One line. Use `NOLINTBEGIN`/`NOLINTEND` only for a few adjacent lines.
- Say why the construct is needed and why it is safe.
- Never suppress a `concurrency-*` or thread-safety finding.
- A deviation that applies across the codebase is recorded once, centrally, and referred to by identifier.

## Dependencies

Do not add a third-party library or a new family of standard headers without checking that the project permits it.
