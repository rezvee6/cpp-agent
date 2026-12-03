// Licence header: replace with your project's header.
#ifndef OSAL_FILE_IMPL_H
#define OSAL_FILE_IMPL_H

#include "osal/file.h"

namespace example::osal
{

/// @brief Production implementation of File on POSIX.
class FileImpl final : public File
{
  public:
    Result<std::size_t> Read(const char* path, Span<char> buffer) const noexcept override;
};

}  // namespace example::osal

#endif  // OSAL_FILE_IMPL_H
