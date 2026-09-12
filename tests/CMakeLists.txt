# Reuse the GoogleTest a parent project already provides (whether it added
# it via FetchContent/add_subdirectory or via find_package); fetching a
# second copy would collide with its gtest/gmock targets. Otherwise fetch a
# pinned copy of our own, with INSTALL_GTEST off so that GoogleTest does not
# add its install rules to this project's install prefix. A system-wide
# GoogleTest is deliberately not searched for: it would make the version
# used for the tests depend on the machine.
if(NOT TARGET GTest::gtest_main AND NOT TARGET gtest_main)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    # Only GoogleTest itself is used, so leave GoogleMock out of the build.
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    # Link GoogleTest against the same (shared) C runtime as the tests on
    # MSVC, where the default would otherwise mismatch.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        # release-1.12.1, pinned by commit hash: a tag can be moved or
        # recreated upstream, and FetchContent executes the fetched CMake
        # code at configure time.
        GIT_TAG 58d77fa8070e8cec2dc1ed015d66b454c8d78850
    )
    FetchContent_MakeAvailable(googletest)
endif()

if(TARGET GTest::gtest_main)
    set(BIGINT_GTEST_MAIN GTest::gtest_main)
else()
    set(BIGINT_GTEST_MAIN gtest_main)
endif()

add_executable(bigint_tests test_bigint.cpp)
target_link_libraries(bigint_tests PRIVATE bigint ${BIGINT_GTEST_MAIN})

# The header compiles without a warning under the strict warning sets of
# GCC and Clang; this option makes CI fail should that ever change. It
# applies to the test target only, so that GoogleTest's own sources are
# built with their default flags.
option(BIGINT_STRICT_WARNINGS
    "Compile the tests with strict warnings treated as errors" OFF)
if(BIGINT_STRICT_WARNINGS)
    if(MSVC)
        target_compile_options(bigint_tests PRIVATE /W4 /WX)
    else()
        target_compile_options(bigint_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow
            -Werror)
    endif()
endif()

include(GoogleTest)
gtest_discover_tests(bigint_tests)
