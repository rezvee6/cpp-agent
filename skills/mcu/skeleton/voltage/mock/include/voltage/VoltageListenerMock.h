// Licence header: replace with your project's header.
#pragma once

#include "voltage/IVoltageListener.h"

#include <gmock/gmock.h>

namespace voltage
{
class VoltageListenerMock : public IVoltageListener
{
public:
    MOCK_METHOD(void, voltageStateChanged, (VoltageState), (override));
};

} // namespace voltage
