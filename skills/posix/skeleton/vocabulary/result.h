// Licence header: replace with your project's header.
#ifndef VOCABULARY_RESULT_H
#define VOCABULARY_RESULT_H

/// @file Default binding for the Result vocabulary role.
///
/// This is a minimal, self-contained stand-in so the skeleton builds with nothing but a C++17 compiler.
/// In a real codebase, bind the role to the project's own type (see ../vocabulary.md) and delete this file.

#include <cstdint>
#include <exception>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace example
{

using ErrorCode = std::int32_t;

/// @brief Translates the error codes of one module into text.
///
/// Domains are objects with static storage duration. They are never owned or destroyed through this base, so the
/// destructor is protected and non-virtual.
class ErrorDomain
{
  public:
    /// @brief Returns a human-readable message for `code`. Never returns an empty view.
    virtual std::string_view MessageFor(ErrorCode code) const noexcept = 0;

  protected:
    constexpr ErrorDomain() noexcept = default;
    ~ErrorDomain() = default;
    ErrorDomain(const ErrorDomain&) = default;
    ErrorDomain& operator=(const ErrorDomain&) = default;
    ErrorDomain(ErrorDomain&&) noexcept = default;
    ErrorDomain& operator=(ErrorDomain&&) noexcept = default;
};

/// @brief An error code together with the domain that defines it, so codes of different modules stay distinct.
class Error final
{
  public:
    /// @param domain Must outlive every copy of this Error; domains have static storage duration.
    /// @param user_message Optional detail. The viewed text must outlive the Error; pass string literals.
    constexpr Error(const ErrorCode code, const ErrorDomain& domain, const std::string_view user_message = {}) noexcept
        : code_{code}, domain_{&domain}, user_message_{user_message}
    {
    }

    /// @brief Returns the raw code, for use in a switch statement.
    constexpr ErrorCode operator*() const noexcept
    {
        return code_;
    }

    std::string_view Message() const noexcept
    {
        return domain_->MessageFor(code_);
    }

    constexpr std::string_view UserMessage() const noexcept
    {
        return user_message_;
    }

    friend constexpr bool operator==(const Error& lhs, const Error& rhs) noexcept
    {
        return (lhs.code_ == rhs.code_) && (lhs.domain_ == rhs.domain_);
    }

    friend constexpr bool operator!=(const Error& lhs, const Error& rhs) noexcept
    {
        return !(lhs == rhs);
    }

  private:
    ErrorCode code_;
    const ErrorDomain* domain_;
    std::string_view user_message_;
};

/// @brief Compares an Error with a module's error-code enumerator. `MakeError(Code)` is found by ADL.
template <typename Code, std::enable_if_t<std::is_enum_v<Code>, bool> = true>
bool operator==(const Error& lhs, const Code rhs) noexcept
{
    return lhs == MakeError(rhs, std::string_view{});
}

/// @brief Wraps the error alternative so it cannot be confused with a value.
template <typename E>
class Unexpected final
{
  public:
    constexpr explicit Unexpected(E error) noexcept(std::is_nothrow_move_constructible_v<E>) : error_{std::move(error)}
    {
    }

    constexpr const E& error() const noexcept
    {
        return error_;
    }

  private:
    E error_;
};

/// @brief Holds either a value of type T or an error of type E.
template <typename T, typename E>
class [[nodiscard]] Expected final
{
  public:
    // Implicit by design, so a function can `return value;` or `return MakeUnexpected(code);`.
    // NOLINTNEXTLINE(google-explicit-constructor): intended implicit conversion, see above
    constexpr Expected(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
        : storage_{std::in_place_index<kValueIndex>, std::move(value)}
    {
    }

    // NOLINTNEXTLINE(google-explicit-constructor): intended implicit conversion, see above
    constexpr Expected(Unexpected<E> unexpected) noexcept(std::is_nothrow_move_constructible_v<E>)
        : storage_{std::in_place_index<kErrorIndex>, std::move(unexpected)}
    {
    }

    constexpr bool has_value() const noexcept
    {
        return storage_.index() == kValueIndex;
    }

    /// @pre has_value(). Violating the precondition terminates the process.
    constexpr const T& value() const noexcept
    {
        const T* const value = std::get_if<kValueIndex>(&storage_);
        if (value == nullptr)
        {
            std::terminate();
        }
        return *value;
    }

    /// @pre has_value(). Violating the precondition terminates the process.
    constexpr T& value() noexcept
    {
        T* const value = std::get_if<kValueIndex>(&storage_);
        if (value == nullptr)
        {
            std::terminate();
        }
        return *value;
    }

    /// @pre !has_value(). Violating the precondition terminates the process.
    constexpr const E& error() const noexcept
    {
        const Unexpected<E>* const unexpected = std::get_if<kErrorIndex>(&storage_);
        if (unexpected == nullptr)
        {
            std::terminate();
        }
        return unexpected->error();
    }

  private:
    static constexpr std::size_t kValueIndex{0U};
    static constexpr std::size_t kErrorIndex{1U};

    std::variant<T, Unexpected<E>> storage_;
};

/// @brief The value of a Result that carries no data, only success or an error.
struct Blank final
{
};

/// @brief Return type of every operation that can fail for reasons the caller must handle.
template <typename T>
using Result = Expected<T, Error>;

using ResultBlank = Expected<Blank, Error>;

/// @brief Builds the error alternative from a module's error-code enumerator. `MakeError(Code, ...)` is found by ADL.
template <typename Code>
Unexpected<Error> MakeUnexpected(const Code code, const std::string_view user_message = {}) noexcept
{
    return Unexpected<Error>{MakeError(code, user_message)};
}

}  // namespace example

#endif  // VOCABULARY_RESULT_H
