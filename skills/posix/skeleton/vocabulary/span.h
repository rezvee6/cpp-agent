// Licence header: replace with your project's header.
#ifndef VOCABULARY_SPAN_H
#define VOCABULARY_SPAN_H

/// @file Default binding for the Span vocabulary role (C++17 has no std::span). See ../vocabulary.md.

#include <array>
#include <cstddef>

namespace example
{

/// @brief A non-owning view of a contiguous sequence. The viewed storage must outlive the Span.
template <typename T>
class Span final
{
  public:
    constexpr Span() noexcept = default;

    constexpr Span(T* const data, const std::size_t size) noexcept : data_{data}, size_{size}
    {
    }

    // Implicit by design, mirroring std::span.
    template <std::size_t N>
    // NOLINTNEXTLINE(google-explicit-constructor): intended implicit conversion, see above
    constexpr Span(std::array<T, N>& array) noexcept : data_{array.data()}, size_{N}
    {
    }

    constexpr T* data() const noexcept
    {
        return data_;
    }

    constexpr std::size_t size() const noexcept
    {
        return size_;
    }

    constexpr bool empty() const noexcept
    {
        return size_ == 0U;
    }

  private:
    T* data_{nullptr};
    std::size_t size_{0U};
};

}  // namespace example

#endif  // VOCABULARY_SPAN_H
