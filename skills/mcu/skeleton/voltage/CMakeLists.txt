add_library(voltage STATIC
    src/voltage/EdgeCounter.cpp
    src/voltage/VoltageMonitor.cpp)
target_include_directories(voltage PUBLIC include)
target_link_libraries(voltage PUBLIC vocabulary PRIVATE skeletonTargetFlags)

if(BUILD_TESTING)
    # Mocks for every interface of this module, for use by this and other modules' tests.
    add_library(voltageMock INTERFACE)
    target_include_directories(voltageMock INTERFACE mock/include)
    target_link_libraries(voltageMock INTERFACE voltage GTest::gmock)

    add_executable(voltageTest
        test/src/voltage/EdgeCounterTest.cpp
        test/src/voltage/VoltageMonitorTest.cpp)
    target_link_libraries(voltageTest PRIVATE voltageMock vocabularyMock vocabularyTestMain)
    gtest_discover_tests(voltageTest)

    # The no-heap rule, checked on the built library.
    add_test(NAME voltageNoHeap
        COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DLIBRARY=$<TARGET_FILE:voltage>
                -P ${PROJECT_SOURCE_DIR}/cmake/CheckNoHeap.cmake)
endif()
