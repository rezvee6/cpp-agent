// Licence header: replace with your project's header.
#pragma once

#include "lifecycle/ILifecycleComponentCallback.h"

#include <gmock/gmock.h>

namespace lifecycle
{
class LifecycleComponentCallbackMock : public ILifecycleComponentCallback
{
public:
    MOCK_METHOD(void, transitionDone, (ILifecycleComponent&), (override));
};

} // namespace lifecycle
