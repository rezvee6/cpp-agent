// Licence header: replace with your project's header.
#ifndef THERMAL_ALARM_SINK_MOCK_H
#define THERMAL_ALARM_SINK_MOCK_H

#include "thermal/alarm_sink.h"

#include <gmock/gmock.h>

namespace example::thermal
{

class AlarmSinkMock : public AlarmSink
{
  public:
    MOCK_METHOD(void, OnStateChanged, (ThermalState), (noexcept, override));
};

}  // namespace example::thermal

#endif  // THERMAL_ALARM_SINK_MOCK_H
