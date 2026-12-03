// Licence header: replace with your project's header.
#pragma once

#include "voltage/VoltageState.h"

namespace voltage
{
class IVoltageListener
{
public:
    /**
     * Called once for each change of state, on the context of the VoltageMonitor.
     * Must return quickly and must not block.
     */
    virtual void voltageStateChanged(VoltageState state) = 0;

protected:
    ~IVoltageListener() = default;
};

} // namespace voltage
