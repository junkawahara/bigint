# Reuse the GoogleTest a parent project already provides (whether it added
# it via FetchContent/add_subdirectory or via find_package); fetching a
# second copy would collide with its gtest/gmock targets. Otherwise fetch a
# pinned copy of our own, with INSTALL_GTEST off so that GoogleTest does not
# add its install rules to this project's install prefix. A system-wide
# GoogleTest is deliberately not searched for: it would make the version
# used for the tests depend on the machine.
if(NOT TARGET GTest::gtest_main AND NOT TARGET gtest_main)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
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

include(GoogleTest)
gtest_discover_tests(bigint_tests)
