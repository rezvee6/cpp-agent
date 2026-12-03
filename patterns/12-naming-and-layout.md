# 12 Naming and layout

This is the category where the four agree least. That is expected: naming is convention, and each convention is internally consistent. A skill must adopt exactly one column of the table below and never blend.

## What all four agree on

- Types are `UpperCamelCase`.
- Names are English, descriptive, and not abbreviated by dropping letters. No Hungarian notation.
- Namespaces are lowercase.
- One class per header/source pair, file named after the class.
- Project headers are included with quotes, system headers with angle brackets.
- Public API is documented with Doxygen comments.
- Every file starts with the licence header.
- Styles are never mixed within a module.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Functions | `lowerCamelCase` | `lowerCamelCase` | `PascalCase` | `PascalCase`; trivial accessors `snake_case()` |
| Variables | `lowerCamelCase` | `lowerCamelCase` | `snake_case` | `snake_case` |
| Private members | `_name` (rule CPP-013) | `m_name` | `name_` | `name_` |
| Public struct members | No prefix for plain data structs | No prefix | No suffix | No suffix |
| Constants | `ALL_CAPS` for static storage; locals as variables | `UPPER_SNAKE_CASE`, including enum values | `kPascalCase`, including enumerators | `kPascalCase` |
| Enumerators | `ALL_CAPS` | `UPPER_SNAKE_CASE` | `kPascalCase` | `kPascalCase` |
| Interfaces | `I` prefix | No prefix | No prefix; `Impl` and `Mock` suffixes | Generic base name, specific derived names |
| Booleans | Start with `is` or `has`; no negated names | Not stated | Not stated | Not stated |
| Type aliases | `UpperCamelCase` | `_t` suffix (`FooString_t`) | `PascalCase` | `PascalCase` |
| Result variables | Not stated | `maybeFoo` for an optional; name contains `result` for an expected | Not stated | Not stated |
| Namespaces | lowercase | `lower_snake_case`, at most two levels | `snake_case` under `score::` | Everything under `pw::`; module namespace beneath |
| File names | `UpperCamelCase.h/.cpp` matching the class | `lower_snake_case.hpp/.cpp/.inl` | `snake_case.h/.cpp` | `snake_case.h/.cc` |
| Include guard | `#pragma once` | `#ifndef IOX_..._HPP` | `#ifndef` from the path; `#pragma once` not allowed | `#pragma once` |
| Column limit | 100 | 120 | 120 | 80 (Google) |
| Indent | 4 | 4 | 4 | 2 (Google) |
| `const` | East (`uint8_t const*`) | West | West | West |
| Braces | Own line | Own line | Own line | Attached (Google) |
| Acronyms | Match the context | Not stated | Not all caps (`XmlStreamReader`) | Google style |

## Module layout

| | Layout |
|---|---|
| OpenBSW | `<module>/include/<module>/`, `src/<module>/`, `doc/`, `mock/`, `test/`, `module.spec`, `CMakeLists.txt`. Folder structure under `include` mirrors namespaces. Module names `lowerCamelCase`. |
| iceoryx | `<area>/include/iox/`, `<area>/source/`; tests in a parallel `test/` tree split into module, integration, mock and stress tests. |
| S-CORE | Flat: `class_name.h`, `class_name.cpp`, `class_name_test.cpp`, `class_name_mock.h` together in the library folder, with `BUILD`, `docs/` and a design diagram. Bazel visibility kept as narrow as possible. |
| Pigweed | `pw_<module>/public/pw_<module>/` for headers, sources and `_test.cc` at module root, `docs.rst`, build files for each build system. Private headers in `pw_<module>_private/`. |

## Notes

- **Member prefix or suffix.** Three different conventions, one per family. OpenBSW's leading underscore is used for members only, and its guide notes that legacy modules may keep an older prefix as long as they stay consistent.
- **`#pragma once` or guards.** S-CORE forbids `#pragma once`; OpenBSW and Pigweed require it. The formatter does not fix this for you.
- **S-CORE says not to copy neighbouring files** as a style reference, because some predate its guide. The same caution applies when extracting style from any real codebase: prefer the written rule where one exists.
- **Comments.** S-CORE asks that a public declaration document ownership transfer, whether arguments may be null, the lifetime of retained references, thread-safety assumptions and performance implications. That list is a good checklist for any API comment.

## Where to look

- `openbsw/doc/dev/guidelines/conventions`: naming (CPP-001 to CPP-023), files, namespaces, comments, statements.
- `openbsw/doc/dev/guidelines/module.rst`: module folder structure.
- `iceoryx/CONTRIBUTING.md`, sections "Naming conventions" and "Doxygen".
- `score-baselibs/docs/cpp-style-guide.md`: the whole guide is 58 lines and written for agents.
- `pigweed/docs/sphinx/style/cpp.rst`, section "Naming".
- Each repository's root `.clang-format`.

## Rule

**MCU profile (OpenBSW column).** Types `UpperCamelCase`; functions and variables `lowerCamelCase`; members `_name`; static constants and enumerators `ALL_CAPS`; interfaces `IName`; booleans `isX`/`hasX`. Files `ClassName.h`/`ClassName.cpp` with `#pragma once`. East const. Module laid out as `include/<module>`, `src/<module>`, `mock`, `test`, `doc`.

**POSIX profile (S-CORE column).** Types and functions `PascalCase`; variables and files `snake_case`; members `name_`; constants and enumerators `kName`; interface `Name`, implementation `NameImpl`, mock `NameMock`. Include guards derived from the path. West const. Source, test and mock side by side.

**Both.** Let `clang-format` decide everything it can. Match the module you are editing if it is consistent, and the written guide if it is not.
