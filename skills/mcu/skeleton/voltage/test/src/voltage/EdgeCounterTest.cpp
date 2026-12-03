// Licence header: replace with your project's header.
#include "voltage/EdgeCounter.h"

#include <interrupts/SuspendResumeAllInterruptsScopedLock.h>

#include <gtest/gtest.h>

namespace
{
using ::voltage::EdgeCounter;

class EdgeCounterTest : public ::testing::Test
{
protected:
    void SetUp() override { ::interrupts::host::reset(); }

    EdgeCounter _counter;
};

/**
 * Test that a new counter reports no edges.
 */
TEST_F(EdgeCounterTest, StartsAtZero) { EXPECT_EQ(0U, _counter.takeCount()); }

/**
 * Test that all edges since the previous call are returned.
 */
TEST_F(EdgeCounterTest, TakeCountReturnsEdgesSinceLastCall)
{
    _counter.onEdgeFromIsr();
    _counter.onEdgeFromIsr();
    _counter.onEdgeFromIsr();

    EXPECT_EQ(3U, _counter.takeCount());
}

/**
 * Test that taking the count starts a new counting period.
 */
TEST_F(EdgeCounterTest, TakeCountResetsTheCounter)
{
    _counter.onEdgeFromIsr();
    (void)_counter.takeCount();

    EXPECT_EQ(0U, _counter.takeCount());
}

/**
 * Test that the count is taken inside exactly one interrupt lock, which is released again.
 */
TEST_F(EdgeCounterTest, TakeCountUsesOneInterruptLockAndReleasesIt)
{
    (void)_counter.takeCount();

    EXPECT_EQ(1U, ::interrupts::host::lockCount());
    EXPECT_EQ(0U, ::interrupts::host::lockDepth());
}

/**
 * Test that recording an edge takes no lock, as required for a function called from an ISR.
 */
TEST_F(EdgeCounterTest, OnEdgeFromIsrTakesNoLock)
{
    _counter.onEdgeFromIsr();

    EXPECT_EQ(0U, ::interrupts::host::lockCount());
}

} // namespace
