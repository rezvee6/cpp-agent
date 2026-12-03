// Licence header: replace with your project's header.
#pragma once

namespace lifecycle
{
class ILifecycleComponent;

/// Implemented by whoever drives the components, normally the lifecycle manager.
class ILifecycleComponentCallback
{
public:
    /// Called by a component when the transition it was asked to perform is complete.
    virtual void transitionDone(ILifecycleComponent& component) = 0;

protected:
    ~ILifecycleComponentCallback() = default;
};

} // namespace lifecycle
