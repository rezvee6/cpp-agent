# Concurrency and lifecycle

The skeleton component is single-threaded by contract, so it shows only the first rule below. The rest comes from the catalogue (`../../patterns/05-concurrency-and-interrupts.md`, `../../patterns/06-lifecycle-and-execution.md`).

## State the guarantee

Every class comment has a "Thread safety:" line. The choices are:

- **Not thread safe.** All calls from one thread. The default; use it unless there is a reason not to.
- **Safe to call concurrently.** Every public method may be called from any thread.
- **Conditionally safe.** Say exactly which methods, or under which condition.

An interface states what it requires of implementers. A callback's documentation says which thread calls it and whether it may block.

## Prefer not to share

Give each piece of mutable state one owning thread and pass work to it, in preference to protecting state with a lock. Reach for a lock when sharing is unavoidable.

## When you lock

- `std::mutex` with `std::lock_guard`; `std::unique_lock` only with a condition variable. Never call `lock()` and `unlock()` by hand.
- Keep the data and its mutex together and private. Better, use the project's wrapper that only gives access to the value while the lock is held.
- Hold a lock for the shortest span that keeps the invariant. Never call a callback, log, or perform I/O while holding it.
- If two locks are ever held together, document the order.
- With Clang, annotate guarded members and lock requirements so the compiler checks them.
- A thread-safety diagnostic is never suppressed. A thread-unsafe C function inside a class makes every instance unsafe; wrap or replace the function.

## Atomics

Use `std::atomic` for a single independent flag or counter. Two atomics that must change together need a lock. State the memory order only when you can justify one weaker than the default.

## Cancellation and shutdown

- Every loop and every blocking wait takes a stop token and returns promptly when stop is requested.
- No detached threads. A thread is owned by an object that requests stop and joins in its destructor.
- A destructor does not block indefinitely.
- Start components in dependency order and destroy them in reverse. The owner that defines a component's lifetime holds it.

## Static storage

- No mutable globals.
- No logic in static initialisers, and no dependence on initialisation order between translation units.
- Constants with static storage are `constexpr`.
- A singleton must not be used during static destruction; use the project's guard if one is unavoidable.
