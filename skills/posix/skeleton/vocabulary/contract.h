// Licence header: replace with your project's header.
#ifndef VOCABULARY_CONTRACT_H
#define VOCABULARY_CONTRACT_H

/// @file Default binding for the Precondition vocabulary role. See ../vocabulary.md.

#include <cstdio>
#include <exception>

namespace example::contract
{

/// @brief Reports a contract violation and terminates. Termination is the safe state of the process.
[[noreturn]] inline void Violated(const char* const condition, const char* const file, const int line) noexcept
{
    // Called on the fatal path only, and the logger must not be a dependency of the contract check.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): last-resort diagnostic before termination
    static_cast<void>(std::fprintf(stderr, "Precondition violated: %s (%s:%d)\n", condition, file, line));
    std::terminate();
}

}  // namespace example::contract

// A macro is required to capture the condition text and the source location.
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): stringification and source location need the preprocessor in C++17
#define EXAMPLE_PRECONDITION(condition) \
    ((condition) ? static_cast<void>(0) : ::example::contract::Violated(#condition, __FILE__, __LINE__))

#endif  // VOCABULARY_CONTRACT_H
