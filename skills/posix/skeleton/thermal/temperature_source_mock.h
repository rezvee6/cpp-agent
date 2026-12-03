// Licence header: replace with your project's header.
#ifndef THERMAL_TEMPERATURE_SOURCE_MOCK_H
#define THERMAL_TEMPERATURE_SOURCE_MOCK_H

#include "thermal/temperature_source.h"

#include <gmock/gmock.h>

namespace example::thermal
{

class TemperatureSourceMock : public TemperatureSource
{
  public:
    MOCK_METHOD(Result<MilliCelsius>, Read, (), (const, noexcept, override));
};

}  // namespace example::thermal

#endif  // THERMAL_TEMPERATURE_SOURCE_MOCK_H
