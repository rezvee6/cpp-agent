// Licence header: replace with your project's header.
#ifndef OSAL_FILE_MOCK_H
#define OSAL_FILE_MOCK_H

#include "osal/file.h"

#include <gmock/gmock.h>

namespace example::osal
{

class FileMock : public File
{
  public:
    MOCK_METHOD(Result<std::size_t>, Read, (const char*, Span<char>), (const, noexcept, override));
};

}  // namespace example::osal

#endif  // OSAL_FILE_MOCK_H
