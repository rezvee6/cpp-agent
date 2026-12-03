// Licence header: replace with your project's header.
#include "osal/file_impl.h"

#include "vocabulary/contract.h"

#include <fcntl.h>
#include <unistd.h>

#include <cerrno>

namespace example::osal
{
namespace
{

class FileErrorDomain final : public ErrorDomain
{
  public:
    std::string_view MessageFor(const ErrorCode code) const noexcept override
    {
        switch (static_cast<FileErrc>(code))
        {
            case FileErrc::kNotFound:
                return "file not found";
            case FileErrc::kPermissionDenied:
                return "permission denied";
            case FileErrc::kIoError:
                return "input/output error";
            default:
                return "unknown file error";
        }
    }
};

constexpr FileErrorDomain kFileErrorDomain{};

// The only place where errno is translated into the project's error type.
FileErrc FromErrno(const int error_number) noexcept
{
    switch (error_number)
    {
        case ENOENT:
            return FileErrc::kNotFound;
        case EACCES:
            return FileErrc::kPermissionDenied;
        default:
            return FileErrc::kIoError;
    }
}

}  // namespace

Error MakeError(const FileErrc code, const std::string_view user_message) noexcept
{
    return Error{static_cast<ErrorCode>(code), kFileErrorDomain, user_message};
}

Result<std::size_t> FileImpl::Read(const char* const path, const Span<char> buffer) const noexcept
{
    EXAMPLE_PRECONDITION(path != nullptr);

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): ::open is variadic by its POSIX signature
    const int descriptor{::open(path, O_RDONLY | O_CLOEXEC)};
    if (descriptor < 0)
    {
        return MakeUnexpected(FromErrno(errno));
    }

    const ssize_t bytes_read{::read(descriptor, buffer.data(), buffer.size())};
    const int read_error{errno};
    static_cast<void>(::close(descriptor));

    if (bytes_read < 0)
    {
        return MakeUnexpected(FromErrno(read_error));
    }
    return static_cast<std::size_t>(bytes_read);
}

}  // namespace example::osal
