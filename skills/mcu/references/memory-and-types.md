# Memory and types

## No heap

Forbidden: `new`, `delete`, `malloc`, `free`, and every standard type that may allocate. That includes `std::vector`, `std::string`, `std::map`, `std::function`, `std::shared_ptr`, `std::unique_ptr` with the default deleter, `std::ostringstream` and `std::thread`.

Allowed:

- Objects with static storage duration or as members of such objects.
- Automatic variables, kept small. Know the stack size of the context you run on; a large buffer belongs in a member, not on the stack.
- Placement new into storage you declared, to construct late or to reconstruct.
- A pool of fixed-size blocks with a compile-time count, where objects really come and go.

The skeleton proves this mechanically: `skeleton/cmake/CheckNoHeap.cmake` inspects the built library and fails if it refers to the allocator, to exception support or to RTTI.

## Sizes

- Every capacity, length and limit is a `constexpr` constant with a name, declared where it is used: `static constexpr size_t FILTER_LENGTH = 4U;`.
- A container that is full reports it to the caller. Nothing drops data silently and nothing grows.
- Size from requirements (longest message, maximum number of listeners), and say where the number comes from if it is not obvious.

## Containers and views

| Need | Use |
|---|---|
| Fixed number of elements | `::etl::array<T, N>` |
| Up to N elements | `::etl::vector<T, N>` |
| Objects that add and remove themselves (listeners, timeouts) | An intrusive list: the node lives in the object |
| Bytes or elements passed to a function | `::etl::span<T const>` to read, `::etl::span<T>` to fill |
| Text passed to a function | `::etl::string_view` |
| Stored callback | `::etl::delegate<Sig>` |

Pass buffers as a span, never as a pointer with a separate length where a span will do.

## Lifetime

- Collaborators are passed to the constructor by reference and stored as references. The object is not copyable, so reference members cost nothing.
- Everything is created at start-up and lives until reset, so "who deletes it" does not arise. What must be documented instead is the order of initialisation and which context touches the object.
- An object whose address is registered somewhere (a listener, a timeout, an intrusive-list node) deletes copy construction and assignment.
- A handle that the framework links into a list (such as a timeout) is a member of the object that schedules it.

## Types

- Fixed-width integers everywhere: `uint8_t`, `uint16_t`, `uint32_t`. Put the unit in the name: `cycleTimeMs`, `undervoltageThresholdMv`.
- `enum class` with a stated underlying type, normally `uint8_t`.
- Unsigned literals carry a `U` suffix.
- `constexpr` for every constant and for simple constructors, so objects can be initialised at compile time and placed in read-only memory.
- `const` on the right: `uint8_t const*`, `Config const&`. By-value parameters are `const` in the definition.
- Initialise every member in the constructor's initialiser list, in declaration order. No partial aggregate initialisation.
- `static_cast` only. A `reinterpret_cast` is confined to a BSP implementation and justified.
- Widen before arithmetic that could overflow: sum `uint16_t` samples in a `uint32_t`.
- Multi-byte fields of a wire format use wire integer types or explicit shifts. Never cast a buffer to a struct.
- No 64-bit atomics; most 32-bit targets cannot provide them without a library.
- Mark a function `constexpr` only if it is used in a constant expression or is trivially small; `constexpr` functions are implicitly inline and can cost flash.
- Avoid virtual functions and templates where neither run-time nor compile-time polymorphism is needed; both cost flash.
