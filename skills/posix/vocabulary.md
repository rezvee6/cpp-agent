# Vocabulary: roles and their bindings

The rules of this profile are written in terms of roles. A role is a job that some type or macro does in every codebase of this kind. The names differ between codebases; the job does not.

Before writing code, fill in the third column for the target codebase. If the codebase has no type for a role, use the default binding from `skeleton/vocabulary/` and say so.

| Role | What it does | Default binding in the skeleton | S-CORE | iceoryx |
|---|---|---|---|---|
| Result | Return type holding a value or an error | `example::Result<T>` in `skeleton/vocabulary/result.h` | `score::Result<T>` | `iox::expected<T, E>` |
| Blank result | Result with no value, success or error only | `example::ResultBlank` | `score::Result<void>`, `score::cpp::expected_blank<E>` | `iox::expected<void, E>` |
| Error | Error code plus the domain that owns it | `example::Error`, `example::ErrorDomain` | `score::result::Error` | An enum per class |
| Make error | Build the error alternative from an enumerator | `MakeUnexpected(Errc::kX)` | `score::MakeUnexpected(...)` | `iox::err(...)` |
| Optional | A value that may be absent, where absence is normal | `std::optional<T>` | `std::optional<T>` | `iox::optional<T>` |
| Span | Non-owning view of contiguous storage | `example::Span<T>` in `skeleton/vocabulary/span.h` | `score::cpp::span<T>` | `iox::span<T>` |
| String view | Non-owning view of text | `std::string_view` | `std::string_view` | `iox::string<N>` for owned fixed strings |
| Precondition | Check a contract; terminate on violation | `EXAMPLE_PRECONDITION(cond)` in `skeleton/vocabulary/contract.h` | `SCORE_LANGUAGE_FUTURECPP_PRECONDITION_PRD(...)` | `IOX_ENFORCE(...)` |
| Logger | Leveled logging | `example::log::LogError() << ...` in `skeleton/vocabulary/log.h` | `score::mw::log::LogError() << ...` | `IOX_LOG(Error, ...)` |
| Callback | Stored callable with fixed capacity | Not in the skeleton | `score::cpp::callback<Sig>` | `iox::function<Sig, N>` |
| Stop token | Cooperative cancellation | Not in the skeleton | `score::cpp::stop_token` | Not surveyed |
| Memory resource | Injected allocator | Not in the skeleton | `score::cpp::pmr::memory_resource*` | Bump allocator, memory pools |
| OS abstraction | The only way to call the OS | `example::osal::File` in `skeleton/osal/file.h` | One class per POSIX header under `score/os` | `IOX_POSIX_CALL(fn)(args)...evaluate()` |
| Test seam | How a test replaces the OS abstraction | Constructor injection of the interface | `MockGuard<Mock>` over an `ObjectSeam` singleton | Not surveyed |
| Licence header | First lines of every file | Placeholder comment | Eclipse/Apache-2.0 block | Eclipse/Apache-2.0 block |
| Build | Build system | CMake | Bazel | CMake, Bazel |

## Rules for binding

- **One binding per role.** If the codebase has a Result type, use it everywhere, including in new code, even if you prefer another.
- **Do not copy `skeleton/vocabulary/` into a codebase that already has these types.** It exists so the skeleton builds on its own.
- **Keep the role's semantics when the binding is weaker.** If the codebase's error type is a bare enum with no domain, still define one enum per module and still convert at module boundaries.
- **A missing role is a finding, not a licence.** If the codebase has no stop token, say that cancellation needs one and propose the smallest addition; do not invent an ad hoc flag in the component.
- **Naming follows the binding's home.** Methods on vocabulary types that mirror the standard library keep its spelling (`has_value()`, `value()`, `size()`), even though the profile's own functions are `PascalCase`.

## The default bindings are deliberately small

`skeleton/vocabulary/` holds about 350 lines: enough for the skeleton to compile and be tested, and no more. It is not a library to grow. In particular it has no monadic operations, no `Result<void>` (use `ResultBlank`), and a logger that writes fixed-size lines to standard error.
