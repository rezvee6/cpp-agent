// Licence header: replace with your project's header.
#pragma once

#include "voltage/IAnalogInput.h"

#include <gmock/gmock.h>

namespace voltage
{
class AnalogInputMock : public IAnalogInput
{
public:
    MOCK_METHOD((::etl::expected<uint16_t, AnalogInputError>), readMillivolts, (), (override));
};

} // namespace voltage
