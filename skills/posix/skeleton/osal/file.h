// Licence header: replace with your project's header.
#ifndef OSAL_FILE_H
#define OSAL_FILE_H

#include "vocabulary/result.h"
#include "vocabulary/span.h"

#include <cstddef>
#include <string_view>

namespace example::osal
{

enum class FileErrc : ErrorCode
{
    kNotFound = 1,
    kPermissionDenied = 2,
    kIoError = 3,
};

Error MakeError(FileErrc code, std::string_view user_message = {}) noexcept;

/// @brief OS abstraction for reading files. Component code calls this and never a POSIX function directly.
///
/// Thread safety: implementations are safe to call concurrently.
class File
{
  public:
    File() noexcept = default;
    virtual ~File() = default;

    /// @brief Reads from the start of the file into `buffer`.
    /// @param path Null-terminated path. Must not be nullptr.
    /// @param buffer Destination. Not retained after the call.
    /// @return Number of bytes read, at most buffer.size(); otherwise the reason the file could not be read.
    virtual Result<std::size_t> Read(const char* path, Span<char> buffer) const noexcept = 0;

  protected:
    File(const File&) = default;
    File& operator=(const File&) = default;
    File(File&&) noexcept = default;
    File& operator=(File&&) noexcept = default;
};

}  // namespace example::osal

#endif  // OSAL_FILE_H
