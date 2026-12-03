// Licence header: replace with your project's header.
#pragma once

#include "lifecycle/ILifecycleComponent.h"

namespace lifecycle
{
/**
 * Base class for a component that runs all its transitions on one context.
 * A derived class implements init(), run() and shutdown() and ends each with transitionDone(),
 * either directly or later from a callback.
 */
class AsyncLifecycleComponent : public ILifecycleComponent
{
public:
    AsyncLifecycleComponent()                                          = default;
    AsyncLifecycleComponent(AsyncLifecycleComponent const&)            = delete;
    AsyncLifecycleComponent& operator=(AsyncLifecycleComponent const&) = delete;

    void initCallback(ILifecycleComponentCallback& callback) override;
    ::async::ContextType getTransitionContext(Transition::Type transition) override;
    void startTransition(Transition::Type transition) override;

protected:
    ~AsyncLifecycleComponent() = default;

    void setTransitionContext(::async::ContextType context);
    void transitionDone();

    virtual void init()     = 0;
    virtual void run()      = 0;
    virtual void shutdown() = 0;

private:
    ILifecycleComponentCallback* _callback = nullptr;
    ::async::ContextType _context          = 0U;
};

} // namespace lifecycle
