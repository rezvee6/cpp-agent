# Memory and types

## Allocation

- A component never calls the global allocator on its own initiative. If it needs dynamic memory, `Create()` takes a memory resource and the component allocates from that.
- Prefer fixed capacity. A buffer or table whose maximum is known is a `std::array` with a named constant for its size. See `path_` in `skeleton/thermal/sysfs_temperature_source.h`.
- When capacity can be exceeded, check and return an error. Never truncate silently and never grow without bound.
- Anything placed in shared memory must be self-contained: fixed size, no raw pointers (use the project's offset pointer), no virtual functions, no members that allocate.

## Ownership and lifetime

- Own with `std::unique_ptr`. Use `std::shared_ptr` only when ownership is really shared, and say why in a comment.
- Borrow with a reference parameter. If the reference is kept after the call returns, the Doxygen comment says "must outlive the returned object", and the member is a pointer documented as never null. A reference member would make the class unassignable.
- A function that stores a Span, string view or pointer beyond the call documents how long the referent must live.
- Declare members so that owners come before the things that refer to them.

## Parameter and return types

| Passing | Use |
|---|---|
| Bytes or elements to read | `Span<const T>` |
| A buffer to fill | `Span<T>` |
| Text to read | `std::string_view` |
| A small trivially copyable value | By value, `const` in the definition |
| Anything larger, read only | `const T&` |
| A collaborator the object keeps | `T&` in `Create()`, stored as a pointer |
| A result | Return it; do not use output parameters |

Order parameters: inputs, then in/out, then outputs.

## Types

- Fixed-width integers (`std::int32_t`, `std::uint8_t`) wherever a value is stored, sent or has a defined range.
- `enum class` with a stated underlying type. Enumerators are `kPascalCase`.
- Give a quantity with a unit its own type. See `MilliCelsius` in `skeleton/thermal/temperature_source.h`: a temperature cannot be passed where a raw count is expected.
- `constexpr` for every constant, with the `k` prefix. No `#define` constants and no bare literals in logic.
- Brace-initialise: `std::int32_t value{0};`.
- `static_cast` only. No C-style casts. A `reinterpret_cast` needs a justification comment.
- Single-argument constructors are `explicit`, unless implicit conversion is the documented purpose of the type.
- Use the project's backports for anything newer than C++17. Do not use a C++20 `std::` type directly.
- Use the project's fixed-capacity callable instead of `std::function`.
