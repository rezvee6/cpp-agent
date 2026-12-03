cmake_minimum_required(VERSION 3.25)
project(posix_profile_skeleton LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SKELETON_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Warnings are errors. Fix them by changing the code, not the flags.
add_library(skeleton_options INTERFACE)
target_compile_options(skeleton_options INTERFACE
    -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wcast-align -Wcast-qual
    -Wold-style-cast -Woverloaded-virtual -Wnon-virtual-dtor -Wimplicit-fallthrough -Wundef -Werror)
target_include_directories(skeleton_options INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
if(SKELETON_SANITIZE)
    target_compile_options(skeleton_options INTERFACE -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_link_options(skeleton_options INTERFACE -fsanitize=address,undefined)
endif()

add_library(osal STATIC osal/file_impl.cpp)
target_link_libraries(osal PUBLIC skeleton_options)

add_library(thermal STATIC
    thermal/thermal_errc.cpp
    thermal/sysfs_temperature_source.cpp
    thermal/thermal_monitor.cpp)
target_link_libraries(thermal PUBLIC skeleton_options)

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    # SYSTEM keeps GoogleTest's own headers out of this project's warning set.
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
        SYSTEM)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    function(skeleton_add_test name)
        add_executable(${name} ${ARGN})
        target_link_libraries(${name} PRIVATE thermal osal GTest::gmock_main)
        gtest_discover_tests(${name})
    endfunction()

    # One test file per class, beside the class.
    skeleton_add_test(file_impl_test osal/file_impl_test.cpp)
    skeleton_add_test(sysfs_temperature_source_test thermal/sysfs_temperature_source_test.cpp)
    skeleton_add_test(thermal_monitor_test thermal/thermal_monitor_test.cpp)
endif()
