cmake_minimum_required(VERSION 3.14)

# The header is the single source of the version number; read it from the
# three BIGINT_VERSION_* macros so that the package version cannot drift
# from what the header reports.
file(STRINGS include/bigint/bigint.hpp _bigint_version_lines
    REGEX "^#define BIGINT_VERSION_(MAJOR|MINOR|PATCH) [0-9]+$")
foreach(_part MAJOR MINOR PATCH)
    set(_bigint_version_${_part} "")
    foreach(_line IN LISTS _bigint_version_lines)
        if(_line MATCHES "^#define BIGINT_VERSION_${_part} ([0-9]+)$")
            set(_bigint_version_${_part} ${CMAKE_MATCH_1})
        endif()
    endforeach()
    if(_bigint_version_${_part} STREQUAL "")
        message(FATAL_ERROR
            "BIGINT_VERSION_${_part} not found in include/bigint/bigint.hpp")
    endif()
endforeach()

project(bigint
    VERSION ${_bigint_version_MAJOR}.${_bigint_version_MINOR}.${_bigint_version_PATCH}
    LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bigint INTERFACE)
target_include_directories(bigint INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

# Declare C++11 as a usage requirement so that consumers (including the
# installed package) are compiled with it, whatever their own default is.
target_compile_features(bigint INTERFACE cxx_std_11)

# The install interface include directory comes from INCLUDES DESTINATION,
# so that it follows CMAKE_INSTALL_INCLUDEDIR instead of a hard-coded path.
install(TARGETS bigint
    EXPORT bigintTargets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT bigintTargets
    FILE bigintTargets.cmake
    NAMESPACE bigint::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bigint
)
configure_file(
    cmake/bigintConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/bigintConfig.cmake
    @ONLY
)
# Without a version file every version-constrained find_package() fails, so
# ship one. ARCH_INDEPENDENT skips the pointer-size check, which does not
# apply to a header-only package.
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/bigintConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/bigintConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/bigintConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bigint
)

# The MIT License requires the notice to travel with the software, so it is
# part of the installed package as well.
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
    DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/licenses/bigint
)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(BIGINT_BUILD_TESTS_DEFAULT ON)
else()
    set(BIGINT_BUILD_TESTS_DEFAULT OFF)
endif()
option(BIGINT_BUILD_TESTS "Build bigint tests" ${BIGINT_BUILD_TESTS_DEFAULT})

if(BIGINT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
