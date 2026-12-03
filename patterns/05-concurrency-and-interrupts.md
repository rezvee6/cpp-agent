# 05 Concurrency and interrupts

## What all four agree on

- Never use a raw OS primitive directly. Every lock, thread and semaphore goes through the project's wrapper.
- Locks are scoped objects (RAII). No manual lock/unlock pairs.
- Thread safety is part of a function's documented contract. If it is not stated, assume the function is not safe to call concurrently.
- Shared mutable state is minimised by design first (single-context ownership, message passing), and protected second.
- Mutable globals are avoided.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Primary model | Cooperative: each component runs in one task *context*; cross-context work is posted with `async::execute` | Threads plus lock-free queues between processes | Threads with executors, `stop_token` cancellation (~145 uses) | Facade over the RTOS; cooperative tasks in `pw_async2` |
| Lock type | `async::LockType`, `async::ModifiableLock` (interrupt-level critical section) | `iox::mutex` built by `MutexBuilder`; `smart_lock` wrapping a value | `std::mutex` with `std::lock_guard` (~210 / ~145) | `pw::sync::Mutex`, `InterruptSpinLock`, `ThreadNotification` |
| ISR protection | `interrupts::SuspendResumeAllInterruptsScopedLock` (~50 uses) | Not applicable (POSIX) | Not applicable (POSIX) | `pw::sync::InterruptSpinLock`; functions documented "ISR safe" |
| Atomics | Rare; single-context design avoids the need | `iox::concurrent::Atomic` wrapper (~60) | `std::atomic` (~130), with an atomic indirection layer for mocking | `std::atomic` (~45); 64-bit atomics banned in portable code |
| Compile-time checking | None | clang-tidy `concurrency-*`; `concurrency-mt-unsafe` may never be suppressed | ThreadSanitizer configuration | Clang thread-safety annotations: `PW_GUARDED_BY`, `PW_LOCKS_EXCLUDED`, `PW_EXCLUSIVE_LOCKS_REQUIRED` (~1,400 combined) |
| Lock-free structures | No | Yes: a documented lock-free queue | Compare-and-swap on shared-memory state in the communication layer | Not surveyed |
| Cancellation | Caller-owned timeout object with `cancel()` | Not surveyed | `score::cpp::stop_token` passed into long-running work | Not surveyed |

## Where they differ

**Avoid sharing or protect sharing.** OpenBSW's answer to most concurrency is architectural: a component belongs to one context, and anything arriving from elsewhere is queued into that context. Locks appear only at the edges, as short interrupt-level critical sections. The POSIX codebases run real threads and lean on mutexes and atomics, so they invest in tooling to catch mistakes.

**Pigweed's annotations are the strongest technique here.** Every guarded member names its lock, and every function names the locks it needs or must not hold. Clang then rejects code that touches a guarded member without the lock. It costs nothing at run time and works on MCU and POSIX alike. None of the other three does this; it is worth adopting in either profile if the compiler is Clang.

**ISR rules (MCU only).** Pigweed writes them down: a function callable from an interrupt must be documented as ISR safe, must not block, allocate or take a lock that is not interrupt safe, and may log only if the logging backend is ISR safe. NMI safety is separate from ISR safety.

**64-bit atomics.** Pigweed bans them in portable code because most 32-bit targets have no lock-free implementation and the link fails without `libatomic`. This applies to any MCU-profile component.

**iceoryx's suppression rule** generalises well: a thread-unsafe C function hidden inside a class makes every instance of that class unsafe, even when each instance lives on its own thread. Never silence that warning; wrap or replace the function.

## Where to look

- `openbsw/libs/bsw/async/include/async/Async.h`: the whole execution API (`execute`, `schedule`, `scheduleAtFixedRate`).
- `openbsw/libs/bsw/asyncFreeRtos/include/async/ModifiableLock.h`: the critical-section lock.
- `iceoryx/doc/design/lockfree_queue.md`: a lock-free queue design with its reasoning.
- `iceoryx/iceoryx_hoofs/concurrent/sync/include/iox/smart_lock.hpp`: a value that can only be reached through its lock.
- `score-baselibs/score/concurrency`: executors, interruptible waits, locked pointers, mockable atomics.
- `pigweed/pw_sync/public/pw_sync/lock_annotations.h` and `pigweed/pw_sync/public/pw_sync/interrupt_spin_lock.h`.
- `pigweed/docs/sphinx/embedded_cpp_guide.rst`, sections "ISR safety", "NMI safety", "Thread safety", "Atomics".

## Rule

**MCU profile.** Give each component exactly one execution context and state it in the class comment. Hand work to another context with `async::execute`; do not call across contexts directly. Protect data shared with an interrupt using a scoped interrupt lock, held for a few instructions only. In an ISR: no blocking, no allocation, no logging unless the backend allows it. No 64-bit atomics.

**POSIX profile.** Use `std::mutex` with `std::lock_guard`. Pass a `score::cpp::stop_token` into any loop or blocking wait so it can be cancelled. Prefer a value wrapped with its lock to a bare mutex beside the data. Run the test suite under ThreadSanitizer.

**Both.** Document thread safety on every public function. Use only the project's lock wrappers. If the compiler is Clang, annotate guarded members and lock requirements. Never suppress a thread-safety diagnostic.
