// Licence header: replace with your project's header.
#pragma once

#include <cstdint>

namespace voltage
{
/**
 * Counts edges reported from an interrupt and hands the total over to task context.
 *
 * This is the pattern for any value written in an ISR and read in a task: the ISR does the
 * minimum, and the task reads and resets inside a short interrupt lock.
 */
class EdgeCounter final
{
public:
    constexpr EdgeCounter()
    : _count(0U)
    {
    }

    EdgeCounter(EdgeCounter const&)            = delete;
    EdgeCounter& operator=(EdgeCounter const&) = delete;

    /**
     * Records one edge. Stops counting at the maximum value instead of wrapping.
     *
     * \note ISR safe. Does not block, lock, allocate or log.
     */
    void onEdgeFromIsr();

    /**
     * Returns the number of edges since the previous call and starts counting from zero.
     *
     * \note Not ISR safe. Call from task context.
     */
    uint32_t takeCount();

private:
    uint32_t volatile _count;
};

} // namespace voltage
