// Licence header: replace with your project's header.
#ifndef VOCABULARY_LOG_H
#define VOCABULARY_LOG_H

/// @file Default binding for the Logger vocabulary role. See ../vocabulary.md.

#include <array>
#include <cstddef>
#include <cstdio>
#include <string_view>

namespace example::log
{

/// @brief Collects one log line in a fixed buffer and writes it when destroyed. Text that does not fit is cut off.
class LogStream final
{
  public:
    explicit LogStream(const std::string_view level) noexcept
    {
        *this << level << ": ";
    }

    ~LogStream() noexcept
    {
        static_cast<void>(std::fwrite(buffer_.data(), sizeof(char), size_, stderr));
        static_cast<void>(std::fputc('\n', stderr));
    }

    LogStream(const LogStream&) = delete;
    LogStream& operator=(const LogStream&) = delete;
    LogStream(LogStream&&) = delete;
    LogStream& operator=(LogStream&&) = delete;

    LogStream& operator<<(const std::string_view text) noexcept
    {
        for (const char character : text)
        {
            if (size_ == buffer_.size())
            {
                break;
            }
            buffer_.at(size_) = character;
            ++size_;
        }
        return *this;
    }

  private:
    static constexpr std::size_t kCapacity{256U};

    std::array<char, kCapacity> buffer_{};
    std::size_t size_{0U};
};

inline LogStream LogError() noexcept
{
    return LogStream{"ERROR"};
}

inline LogStream LogWarn() noexcept
{
    return LogStream{"WARN"};
}

inline LogStream LogInfo() noexcept
{
    return LogStream{"INFO"};
}

}  // namespace example::log

#endif  // VOCABULARY_LOG_H
