# Testing

Worked examples: `skeleton/thermal/thermal_monitor_test.cpp`, `skeleton/thermal/sysfs_temperature_source_test.cpp`, `skeleton/osal/file_impl_test.cpp`.

## Files and names

- `class_name_test.cpp` beside `class_name.cpp`; `class_name_mock.h` beside the interface.
- Everything inside an anonymous namespace, inside the module's namespace.
- A suite without a fixture is `<Class><Aspect>Test` (`ThermalMonitorCreateTest`). A fixture is `<Class>Fixture`.
- A test name states the behaviour as a sentence in PascalCase: `PollForwardsSourceErrorAndKeepsState`.
- The object under test is `unit_`. Mocks are `<thing>_`.

## Shape of a test

```cpp
TEST_F(ThermalMonitorFixture, PollNotifiesSinkWhenStateChangesToWarning)
{
    // Given a temperature above the warning threshold
    GivenTemperature(kWarm);

    // Expecting exactly one notification carrying the new state
    EXPECT_CALL(sink_, OnStateChanged(ThermalState::kWarning)).Times(1);

    // When polling
    static_cast<void>(unit_.Poll());
}
```

- **Given**: set-up. More than a couple of lines goes into the fixture or a `Given...()` helper.
- **Expecting** (optional): an `EXPECT_CALL`, only when the mock call is what the test is about.
- **When**: the one call under test.
- **Then**: assertions on the result.
- One behaviour per test. If you need "and" in the name twice, split it.
- No `if`, no loops. Expected values are named constants.

## Mocks

- Generate with gMock. Never hand-write a mock.
- Default behaviour: `ON_CALL` in the fixture or a helper.
- `EXPECT_CALL` only for the single interaction the test verifies. A test with many unrelated expectations is testing the implementation.
- Use `NiceMock` so unrelated calls stay quiet; assert absence explicitly with `.Times(0)`.
- Prefer a design that needs fewer mocks to a test that needs more.

## What must be covered

- The success path of every public function.
- Every error each function can return. For errors that originate in a collaborator, make the mock return the error.
- Every rejection in `Create()`.
- Every precondition, with a death test: `EXPECT_DEATH(call, "Precondition violated")`. Name the suite `...DeathTest`.
- Boundaries: empty, maximum, one past maximum, negative, just inside and just outside each threshold.
- For an OS abstraction implementation, test against the real OS with temporary files; do not mock the thing under test.

## Asserting on Results

```cpp
ASSERT_TRUE(result.has_value());        // ASSERT: the next line would terminate otherwise
EXPECT_EQ(result.value(), expected);

ASSERT_FALSE(result.has_value());
EXPECT_TRUE(result.error() == Errc::kX);
```

## Before calling it done

Run the tests in a normal build and again under AddressSanitizer and UndefinedBehaviorSanitizer. For anything with threads, also under ThreadSanitizer. A disabled test needs a ticket reference and a reason.
