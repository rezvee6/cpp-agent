# Platform and inter-process communication

## Calling the operating system

Component code includes no POSIX header and calls no POSIX function. It calls the OS abstraction.

- If the abstraction lacks the call you need, add it there: one method on the interface, the implementation, and the mock. See `skeleton/osal/file.h`, `skeleton/osal/file_impl.cpp`, `skeleton/osal/file_mock.h`.
- An abstraction method is `const noexcept` and returns a Result carrying the abstraction's own error enum.
- `errno` is read immediately after the failing call and translated in one function (`FromErrno()` in the skeleton). No code above the abstraction sees `errno`.
- Always close what you open, on every path. Read `errno` before any call that could overwrite it.
- Open file descriptors with close-on-exec.
- No `#ifdef` on the platform in component code. Differences between Linux and QNX live behind the abstraction.

## Substituting it in tests

The skeleton injects the abstraction through `Create()`. Some codebases instead expose it as a replaceable singleton (S-CORE's `ObjectSeam` and `MockGuard`). Use whichever the codebase uses; do not mix. Either way, tests exercise the failure of each OS call the component makes.

## Configuration

Hardware paths, device names, thresholds and sizes arrive as arguments to `Create()`. They are validated there and never hard-coded in the component.

## Sending data between processes

These rules apply when the component publishes or consumes data over shared-memory middleware. Nothing in the skeleton exercises them; see `../../patterns/08-communication-and-diagnostics.md`.

- A payload type is self-contained: fixed size, trivially copyable, no pointers, no virtual functions, no members that allocate. Use fixed-capacity containers and fixed-length strings.
- Define the payload in one header shared by the sender and the receiver.
- Publish by loan: ask the middleware for a slot, construct the sample in place, publish. Loaning can fail; handle it with a stated policy (drop and count, or report).
- Do not keep a received sample longer than needed; holding it holds the slot.
- A receive callback returns quickly. It copies what it needs and hands work to the component's own thread.
- Validate what you receive (version, length, ranges) before using it, exactly as for any external input.
- Fix the byte order and layout of anything that leaves the machine. Never cast a receive buffer to a struct.
