// Licence header: replace with your project's header.
#pragma once

/**
 * \file
 * Stand-in for the component lifecycle role. The API shape follows Eclipse OpenBSW's lifecycle
 * library. In a real codebase, use the framework's own header (see ../vocabulary.md).
 */

#include "async/Types.h"

#include <cstdint>

namespace lifecycle
{
class ILifecycleComponentCallback;

class ILifecycleComponent
{
public:
    struct Transition
    {
        enum class Type : uint8_t
        {
            INIT     = 0,
            RUN      = 1,
            SHUTDOWN = 2
        };
    };

    /// Registers the callback on which the component reports completed transitions.
    virtual void initCallback(ILifecycleComponentCallback& callback) = 0;

    /// The context on which the given transition runs.
    virtual ::async::ContextType getTransitionContext(Transition::Type transition) = 0;

    /// Starts a transition. Completion is reported later through the callback.
    virtual void startTransition(Transition::Type transition) = 0;

protected:
    ~ILifecycleComponent() = default;
};

} // namespace lifecycle
