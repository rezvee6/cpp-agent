# 09 Logging

## What all four agree on

- One project logger. No `printf`, `std::cout` or `std::cerr` in component code.
- Fixed severity levels, filterable at build time and at run time.
- Every message is tagged with the component or module it came from.
- Logging must be cheap enough to leave in: no allocation, and format work deferred or removed where possible.
- Log an error once, where it is first known to be an error. Do not log it again at each level it passes through.
- Logging never replaces returning the error.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Call shape | `Logger::error(UDS, "send(): invalid target 0x%x", id);` | `IOX_LOG(Error, "text " << value);` | `score::mw::log::LogError() << "text " << value;` | `PW_LOG_ERROR("text %d", value);` |
| Style | printf-style, component as first argument | Stream inside a macro | Stream | printf-style macro |
| Component tag | Declared per module with a logger-component macro | None at the call site | Not surveyed | `PW_LOG_MODULE_NAME` defined per source file |
| Levels | debug, info, warn, error, critical | Trace, Debug, Info, Warn, Error, Fatal | Verbose, Debug, Info, Warn, Error, Fatal | DEBUG, INFO, WARN, ERROR, CRITICAL |
| Most used level | error (~120), debug (~110), warn (~95) | Error (~375), Warn (~110) | Error dominates in the communication layer | Not counted by level (~1,540 calls) |
| Back end | Output, formatter and time source are interfaces; buffered and console outputs provided | Internal logger | Back-end table selected by configuration | Facade; tokenised back end replaces strings with IDs |
| Rate limiting | Not surveyed | Not surveyed | Not surveyed | `PW_LOG_EVERY_N`, `PW_LOG_EVERY_N_DURATION` |

## Where they differ

**printf-style or stream.** The MCU codebases use printf-style. It keeps the format string as a single constant, which makes it possible to strip the string from the binary and send an ID plus arguments instead (Pigweed's tokenised logging). The POSIX codebases use streams, which are type-safe and easier to extend, and cost more code at every call site. For the MCU profile the printf form is the right default for that reason.

**Fatal logs.** iceoryx reserves the top level for use together with its error handler: a fatal log should be accompanied by the call that actually stops the process. Logging "fatal" and carrying on is a defect.

**Pigweed has the only written guidance on what to log**, and it transfers directly:

- Log errors as soon as they are unambiguously errors, meaning they will be reported to the caller. Do not log failures the module handles itself.
- Log the failure of an overall workflow at the level that started it, so the message has context.
- Keep informational logs of non-failure conditions rare. Rate-limit anything periodic.
- A library logs specific errors at debug level and lets the application choose what to surface; an application uses the higher levels freely because its errors are actionable.

**ISR context.** Log from an interrupt only if the back end is documented as ISR safe (Pigweed). The safe default is to set a flag or counter in the ISR and log from task context.

## Where to look

- `openbsw/libs/bsw/logger`: logger, component declaration, output back ends.
- `iceoryx/doc/design/error-handling.md`, sections "Logging" and "Log levels"; `iceoryx/doc/design/logging.md`.
- `score-baselibs/score/mw/log`.
- `pigweed/docs/sphinx/style/cpp.rst`, section "Logging" ("Log in the right spot", "Log at the correct level", "Log the right information").
- `pigweed/pw_log`, `pigweed/pw_log_tokenized`.

## Rule

**MCU profile.** Declare one logger component per module. Log with `Logger::<level>(COMPONENT, "format", args...)`. Keep format strings literal. Do not log from an ISR.

**POSIX profile.** Log with the stream API at the correct level. Include the failing value and the error's own text (`result.error()`), not just a fixed sentence.

**Both.** Log an error once, at the point it becomes an error to the caller. Include the identifiers needed to act on it (which instance, which ID, expected versus actual). No periodic info logs without rate limiting. A fatal log is always followed by the fatal handler.
