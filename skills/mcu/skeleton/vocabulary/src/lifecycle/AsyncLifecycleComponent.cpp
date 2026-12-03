// Licence header: replace with your project's header.
#include "lifecycle/AsyncLifecycleComponent.h"

#include "lifecycle/ILifecycleComponentCallback.h"

namespace lifecycle
{
void AsyncLifecycleComponent::initCallback(ILifecycleComponentCallback& callback)
{
    _callback = &callback;
}

::async::ContextType
AsyncLifecycleComponent::getTransitionContext(Transition::Type const /* transition */)
{
    return _context;
}

void AsyncLifecycleComponent::startTransition(Transition::Type const transition)
{
    // The real framework posts this to the transition context. The host stand-in calls directly.
    switch (transition)
    {
        case Transition::Type::INIT:
        {
            init();
            break;
        }
        case Transition::Type::RUN:
        {
            run();
            break;
        }
        default:
        {
            shutdown();
            break;
        }
    }
}

void AsyncLifecycleComponent::setTransitionContext(::async::ContextType const context)
{
    _context = context;
}

void AsyncLifecycleComponent::transitionDone()
{
    if (_callback != nullptr)
    {
        _callback->transitionDone(*this);
    }
}

} // namespace lifecycle
