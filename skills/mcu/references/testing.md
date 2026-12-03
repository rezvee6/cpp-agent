# Testing

Worked examples: `skeleton/voltage/test/src/voltage/VoltageMonitorTest.cpp` and `skeleton/voltage/test/src/voltage/EdgeCounterTest.cpp`.

## Files and names

- Tests live in the module's `test/` folder, mirroring `src/`. Mocks live in the module's `mock/` folder, so other modules can use them.
- Everything inside an anonymous namespace.
- The suite for class `X` is `XTest`. A suite for asserts is `XDeathTest`.
- A test name describes the behaviour in CamelCase: `ReportsUndervoltageOnceAfterDebounce`.

## Every test has a description

```cpp
/**
 * Test that undervoltage is reported exactly once after the debounce time.
 *
 * The voltage stays low for much longer than the debounce time; the listener must still be
 * called only once.
 */
TEST_F(VoltageMonitorTest, ReportsUndervoltageOnceAfterDebounce)
```

A Doxygen block before each test: a mandatory one-line summary of what is verified, and a longer explanation for anything not obvious. A reviewer must be able to tell from it whether the test does what the author meant.

## Shape of a test

- One behaviour per test.
- No logic: no `if`, no loops. Expected values and times are named constants, not calculations.
- Arrange, act, assert, separated by blank lines.
- Shared set-up goes in the fixture's `SetUp()` or a small helper such as `startMonitor()`.

## Time

Never sleep and never depend on real time. Drive the scheduler:

```cpp
startMonitor();
::async::host::advance(UNTIL_STATE_REPORTED_MS);
EXPECT_EQ(VoltageState::UNDERVOLTAGE, _monitor.getState());
```

Reset the scheduler and any other host test state in `SetUp()`, so tests do not affect each other. Name the durations after what they mean in the test, and say in a comment how they follow from the configuration.

## Mocks

- Prefer code that is testable without mocks. Reach for one where modules are otherwise tightly coupled.
- Generate with gMock; never hand-write.
- Provide a mock for every interface the module defines, and instantiate each in at least one test so it stays compatible with the interface.
- Instantiate as `StrictMock`: a call the test did not expect is a failure. Use `NiceMock` only for a collaborator that is irrelevant to the suite.
- With strict mocks, absence needs no extra code: "does not sample before run" is a test with no expectation on the input.

## What must be covered

- Each lifecycle transition reports `transitionDone()`.
- Nothing happens before `run` and nothing happens after `shutdown`.
- Every state transition, at its boundary: one cycle before it must not have happened, at the cycle it must.
- Every error a collaborator can return, and recovery from it.
- "Exactly once" behaviours (a notification, a log line) over a period much longer than needed.
- Every assert, with a death test matching the assert's text.
- For code shared with an ISR: the task side takes exactly one interrupt lock and releases it; the ISR side takes none.

## Before calling it done

Run the tests in a normal build and again under AddressSanitizer and UndefinedBehaviorSanitizer. Run the no-heap check. Test code is compiled with the same warnings as errors as production code.
