# Stand-ins for the framework roles. Replace with the real framework in a real codebase.
add_library(vocabulary STATIC
    src/async/HostScheduler.cpp
    src/lifecycle/AsyncLifecycleComponent.cpp
    src/interrupts/SuspendResumeAllInterruptsScopedLock.cpp
    src/util/logger/Logger.cpp
    src/platform/AssertHandler.cpp)
target_include_directories(vocabulary PUBLIC include)
target_link_libraries(vocabulary PUBLIC skeletonWarnings PRIVATE skeletonTargetFlags)

if(BUILD_TESTING)
    add_library(vocabularyMock INTERFACE)
    target_include_directories(vocabularyMock INTERFACE mock/include)
    target_link_libraries(vocabularyMock INTERFACE vocabulary GTest::gmock)

    add_library(vocabularyTestMain STATIC test/src/TestMain.cpp)
    target_link_libraries(vocabularyTestMain PUBLIC vocabulary GTest::gmock)

    add_test(NAME vocabularyNoHeap
        COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DLIBRARY=$<TARGET_FILE:vocabulary>
                -P ${PROJECT_SOURCE_DIR}/cmake/CheckNoHeap.cmake)
endif()
