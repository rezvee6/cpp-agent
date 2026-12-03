cmake_minimum_required(VERSION 3.25)
project(mcu_profile_skeleton LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SKELETON_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

include(FetchContent)
# SYSTEM keeps third-party headers out of this project's warning set.
FetchContent_Declare(etl
    GIT_REPOSITORY https://github.com/ETLCPP/etl.git
    GIT_TAG 20.49.0
    GIT_SHALLOW TRUE
    SYSTEM)
FetchContent_MakeAvailable(etl)

# Warnings are errors. Fix them by changing the code, not the flags.
add_library(skeletonWarnings INTERFACE)
target_compile_options(skeletonWarnings INTERFACE
    -Wall -Wextra -Wvla -Woverloaded-virtual -Wconversion -Wsign-conversion -Wshadow
    -Wcast-align -Wcast-qual -Wold-style-cast -Wimplicit-fallthrough -Wundef -Werror)
target_include_directories(skeletonWarnings INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/etlProfile)
target_link_libraries(skeletonWarnings INTERFACE etl::etl)
if(SKELETON_SANITIZE)
    target_compile_options(skeletonWarnings INTERFACE
        -fsanitize=address,undefined -fno-sanitize=vptr -fno-sanitize-recover=all
        -fno-omit-frame-pointer)
    # The vptr check needs RTTI, which production code is built without.
    target_link_options(skeletonWarnings INTERFACE -fsanitize=address,undefined)
endif()

# The flags of the target build, applied to production code on the host as well, so that code
# which needs exceptions, RTTI or guarded statics fails to build here and not only on target.
add_library(skeletonTargetFlags INTERFACE)
target_compile_options(skeletonTargetFlags INTERFACE
    -fno-exceptions -fno-rtti -fno-threadsafe-statics)

include(CTest)
if(BUILD_TESTING)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
        SYSTEM)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)
endif()

add_subdirectory(vocabulary)
add_subdirectory(voltage)
