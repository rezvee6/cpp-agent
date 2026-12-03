# 01 Memory and ownership

## What all four agree on

- No hidden allocation. A function never allocates behind the caller's back; if memory is needed, the caller supplies storage or an allocator.
- Capacity is part of the type or fixed at initialisation. Containers that can run out report it instead of growing.
- Non-owning views (`span`, `string_view`) are the default parameter type for buffers and text.
- Placement new into pre-reserved storage is acceptable; it is the standard way to defer construction without a heap.
- Lifetime is made structural where possible: dependencies are passed by reference to the constructor and outlive the object.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Heap policy | Forbidden: `new`/`delete` not allowed, every variable statically assigned | Forbidden: "no heap is allowed" | Allowed, via `score::cpp::pmr` memory resources and smart pointers | Forbidden in core; optional features must take a `pw::Allocator&` |
| Evidence | 0 non-placement `new`, 39 placement `new` | 0 `throw`, 60 placement `new`, a handful of `new` hits | ~475 `std::unique_ptr`, ~430 `score::cpp::pmr::*`, ~365 `std::vector` | ~520 `Allocator&` parameters, ~300 `Vector<`, ~95 `std::vector` |
| Containers | ETL: `::etl::vector`, `::etl::array`, `::etl::pool`, intrusive lists | Own: `iox::vector`, `iox::string<N>`, `FixedPositionContainer`, `UninitializedArray` | `std::` and `pmr` containers; `DynamicArray` and `NonRelocatableVector`, sized once at construction | Own: `pw::Vector`, `InlineString`, `InlineDeque`, `IntrusiveList` |
| Buffers | `::etl::span` (~1,000 uses, the dominant vocabulary type) | `iox::span` | `score::cpp::span` (~385) | `pw::span`, `ByteSpan`, `ConstByteSpan` (~1,700 combined) |
| Shared memory | Not applicable | `RelativePointer`, `relocatable_ptr`, bump allocator | `OffsetPtr`, `ManagedMemoryResource` | Not applicable |
| Deferred construction | Placement new, `::etl::optional`, `::etl::singleton_base` | `iox::optional<T>&` out-parameter filled by a builder | `std::optional`, `Create()` factories | `PW_CONSTINIT`, `NoDestructor`, `constexpr` constructors |

## Where they differ

**Is the heap available at all?** The MCU pair and iceoryx say no. S-CORE says yes, but only through an injected memory resource, so the choice of arena stays with the integrator. Pigweed takes the middle line that suits a library: none by default, and an explicit allocator parameter where a feature needs one.

**Pointers inside shared memory.** Only iceoryx and S-CORE face this. Both replace raw pointers in shared segments with offset-based pointers, because each process maps the segment at a different address. iceoryx's design notes add that shared types must have no virtual member functions.

**Who owns what.** S-CORE uses `std::unique_ptr` and `std::shared_ptr` for ownership because it has a heap. The no-heap codebases have almost no owning pointers: objects are static or members, and everything else is a reference or span. Pigweed states the rule most clearly: an API taking a raw pointer must document ownership, and an API that stores a reference or span beyond the call must document the required lifetime.

## Where to look

- `openbsw/doc/dev/guidelines/conventions/disallowed.rst`: the heap, RTTI and exception bans with reasons.
- `iceoryx/iceoryx_hoofs/container/include/iox/vector.hpp`: a fixed-capacity vector whose `emplace_back` returns `bool`.
- `iceoryx/iceoryx_hoofs/memory/include/iox/relative_pointer.hpp` and `iceoryx/doc/design/relocatable_pointer.md`: pointers that survive different mappings.
- `score-communication/score/memory/shared`: managed memory resources and offset pointers.
- `pigweed/pw_allocator` and `pigweed/pw_containers`: allocator interface and inline containers.
- `pigweed/docs/sphinx/style/cpp.rst`, sections "Memory allocation" and "Ownership and lifetime".

## Rule

**Profile A (MCU).** Never use `new`, `delete`, `malloc` or any allocating standard container. Give every object static or automatic storage. Use `::etl::vector<T, N>`, `::etl::array`, `::etl::pool` and intrusive lists. Pass buffers as `::etl::span<uint8_t const>` (read) or `::etl::span<uint8_t>` (write). Use placement new only into storage you declared statically. Size every container from a named constant.

**Profile B (SoC).** Allocate only through a `score::cpp::pmr::memory_resource` handed to you; never call the global allocator on a hot or safety-relevant path after initialisation. Express ownership with `std::unique_ptr`; use `std::shared_ptr` only when ownership is really shared. Anything placed in shared memory must be trivially relocatable: fixed capacity, `OffsetPtr` instead of raw pointers, no virtual functions.

**Both.** Take dependencies by reference in the constructor. Document the lifetime of any reference, pointer or span you keep after a call returns.
