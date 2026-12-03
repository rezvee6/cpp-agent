# 10 Testing

## What all four agree on

- GoogleTest, or an API-compatible subset of it.
- Unit tests are required for new code and run on the host, not only on target.
- Tests exercise the public interface. They are black-box tests of behaviour.
- One behaviour per test, named for that behaviour.
- Tests live in an anonymous namespace.
- Failure paths are tested as deliberately as success paths.

## Side by side

| | OpenBSW | iceoryx | S-CORE | Pigweed |
|---|---|---|---|---|
| Framework | GoogleTest, vendored | GoogleTest (1.10 compatible) | GoogleTest via a Bazel macro | `pw_unit_test`, with a GoogleTest-like API |
| File naming and place | `test/` folder per module; `XTest` suite for class `X` | `test/moduletests`, `integrationtests`, `mocktests`, `stresstests` | `class_name_test.cpp` beside the source | `name_test.cc` beside the source (~810 files) |
| Test naming | `TEST_F(MemoryQueueTest, WriteToFullQueue)` | Descriptive, plus a UUID per test | PascalCase; suite suffix `Test` without a fixture, `Fixture` with one | Suite named for the unit, case for the behaviour |
| Required metadata | Doxygen block above each test stating what is verified | `RecordProperty("TEST_ID", "<uuid>")` in every test (~4,300) | Links from tests to requirements | None |
| Structure | No logic in tests; expected values are constants | See its best-practice guide | Given / (Expecting) / When / Then | Split independent scenarios into separate tests |
| Mock strictness | `StrictMock` by rule (~440 strict, ~100 nice) | Not stated | `ON_CALL` for defaults in the fixture, `EXPECT_CALL` only for what the test is about | Not stated |
| Mock location | Module's own `mock/` folder; provide a mock for every interface; generate with gMock, never by hand | Not surveyed | `class_name_mock.h` beside the interface | Not surveyed |
| Fatal paths | Not surveyed | Custom error handler installed for tests | Death tests and contract-violation checks (~700) | `PW_NC_TEST` negative-compilation tests (~660); fuzz tests (~115) |
| Result helpers | Plain comparisons | `.has_error()` checks | `.has_value()` checks | `PW_TEST_EXPECT_OK`, `PW_TEST_ASSERT_OK` (~2,280) |
| Disabled tests | Not stated | `GTEST_SKIP()` with a ticket number and reason | Not stated | Not stated |

## Where they differ

**Strict or lenient mocks.** OpenBSW mandates `StrictMock`: any call the test did not expect fails it. S-CORE asks for the opposite discipline by a different route: put default behaviour in the fixture with `ON_CALL`, and reserve `EXPECT_CALL` for the single interaction the test exists to check. Strict mocks catch more and break more often on refactoring; the S-CORE rule keeps tests focused. Both reject the common failure mode, which is a test with ten unrelated expectations.

**Mocks as a last resort.** OpenBSW says it plainly: prefer code that is testable without mocks, and reach for one only when modules are tightly coupled.

**Traceability.** iceoryx gives every test a UUID so a test keeps its identity when renamed or moved. S-CORE links tests to requirement IDs. OpenBSW requires a prose description stating which feature is verified. All three exist because a safety process needs to show which test covers which requirement. If your process needs traceability, pick one mechanism and apply it to every test.

**Negative-compilation tests** are unique to Pigweed and valuable for template-heavy or `static_assert`-guarded code: they assert that misuse fails to compile.

**S-CORE's structure** is the most prescriptive and works as a template (illustrative code, not taken from the repository):

```cpp
TEST_F(SensorReaderFixture, ReadReturnsErrorWhenBusIsBusy)
{
    // Given a reader whose bus reports busy
    ON_CALL(bus_mock_, Transfer(_)).WillByDefault(Return(MakeUnexpected(BusErrc::kBusy)));

    // When reading a channel
    const auto result = unit_.Read(kChannel);

    // Then the busy error is forwarded
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BusErrc::kBusy);
}
```

## Where to look

- `openbsw/doc/dev/guidelines/unittests.rst`: naming, descriptions, mocks, shared test configuration.
- `iceoryx/doc/website/concepts/best-practice-for-testing.md`: a worked example of improving a poor test.
- `iceoryx/CONTRIBUTING.md`, section "Testing".
- `score-communication/score/mw/com/test/testing_guidelines.md`: Given/When/Then, `EXPECT_CALL` versus `ON_CALL`, fixtures, testing interfaces that take `unique_ptr`.
- `score-baselibs/score/os/ObjectSeam.h`: `MockGuard`.
- `pigweed/AGENTS.md`, section "Testing"; `pigweed/pw_unit_test`.

## Rule

**MCU profile.** Put tests in the module's `test/` folder, suite named `<Class>Test`. Write a Doxygen description above each test. No `if` or loops in a test; expected values are literals. Instantiate mocks as `StrictMock`. Ship a mock for every interface the module defines, in its `mock/` folder.

**POSIX profile.** Name the file `<class_name>_test.cpp` beside the source. Structure each test as Given / When / Then with those comments. Defaults go in the fixture with `ON_CALL`; use `EXPECT_CALL` only for the interaction under test. Add a death test for every precondition.

**Both.** One behaviour per test. Test every error return and every contract. Anonymous namespace. No disabled test without a ticket reference.
