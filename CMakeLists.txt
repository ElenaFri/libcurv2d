cmake_minimum_required(VERSION 3.16)

project(curv2d
    VERSION 0.1.0
    DESCRIPTION "Lightweight, portable C library for 2D parametric curves"
    LANGUAGES C)

# ---- Standard: ISO C17, no compiler extensions -----------------------------
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

# ---- Options ---------------------------------------------------------------
option(CURV2D_BUILD_SHARED   "Build the shared library"      ON)
option(CURV2D_BUILD_STATIC   "Build the static library"      ON)
option(CURV2D_BUILD_TESTS    "Build the unit tests"          ON)
option(CURV2D_BUILD_EXAMPLES "Build the examples"           ON)
option(CURV2D_BUILD_BENCH    "Build the sampling micro-benchmark (not run by CTest)" OFF)
option(CURV2D_ENABLE_WARNINGS "Enable a strict warning set"  ON)
option(CURV2D_WARNINGS_AS_ERRORS "Treat warnings as errors"  OFF)
option(CURV2D_ENABLE_COVERAGE "Build with code coverage instrumentation" OFF)

# Under Emscripten we build a WebAssembly module (bindings/wasm) rather than a
# native shared object, and host test/example executables are not run via CTest.
if(EMSCRIPTEN)
    set(CURV2D_BUILD_TESTS OFF)
    set(CURV2D_BUILD_EXAMPLES OFF)
    set(CURV2D_BUILD_SHARED OFF)
endif()

# ---- Sources ---------------------------------------------------------------
set(CURV2D_SOURCES
    src/core/curve.c
    src/core/status.c
    src/core/version.c
    src/core/transform.c
    src/core/bounds.c
    src/core/trig.c
    src/curves/circle.c
    src/curves/ellipse.c
    src/curves/trochoid.c
    src/curves/spiral.c)

# libm is a separate library only on some platforms (notably Linux).
if(NOT (EMSCRIPTEN OR WIN32 OR APPLE))
    set(CURV2D_MATH_LIB m)
else()
    set(CURV2D_MATH_LIB "")
endif()

# Strict, portable warning set for GCC and Clang.
set(CURV2D_WARNING_FLAGS "")
if(CURV2D_ENABLE_WARNINGS AND (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang"))
    set(CURV2D_WARNING_FLAGS
        -Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes
        -Wmissing-prototypes -Wconversion -Wdouble-promotion)
    if(CURV2D_WARNINGS_AS_ERRORS)
        list(APPEND CURV2D_WARNING_FLAGS -Werror)
    endif()
endif()

# Code coverage instrumentation (GCC/Clang). Applied to the library and the
# tests; the CI coverage job filters the report down to src/.
set(CURV2D_COVERAGE_FLAGS "")
if(CURV2D_ENABLE_COVERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        set(CURV2D_COVERAGE_FLAGS --coverage -O0 -g -fno-inline)
    else()
        message(FATAL_ERROR "CURV2D_ENABLE_COVERAGE requires GCC or Clang")
    endif()
endif()

# Helper applying the common configuration to a library target.
function(curv2d_configure_library target)
    target_include_directories(${target}
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(${target} PUBLIC c_std_17)
    target_compile_options(${target} PRIVATE ${CURV2D_WARNING_FLAGS})
    if(CURV2D_COVERAGE_FLAGS)
        # Instrument the library sources (PRIVATE) and make every consumer
        # (tests, examples) link the coverage runtime via propagation (PUBLIC).
        target_compile_options(${target} PRIVATE ${CURV2D_COVERAGE_FLAGS})
        target_link_options(${target} PUBLIC --coverage)
    endif()
    if(CURV2D_MATH_LIB)
        target_link_libraries(${target} PUBLIC ${CURV2D_MATH_LIB})
    endif()
    set_target_properties(${target} PROPERTIES OUTPUT_NAME curv2d)
endfunction()

set(CURV2D_PRIMARY_TARGET "")

if(CURV2D_BUILD_STATIC)
    add_library(curv2d_static STATIC ${CURV2D_SOURCES})
    add_library(curv2d::static ALIAS curv2d_static)
    curv2d_configure_library(curv2d_static)
    set(CURV2D_PRIMARY_TARGET curv2d_static)
endif()

if(CURV2D_BUILD_SHARED)
    add_library(curv2d_shared SHARED ${CURV2D_SOURCES})
    add_library(curv2d::shared ALIAS curv2d_shared)
    curv2d_configure_library(curv2d_shared)
    set_target_properties(curv2d_shared PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR})
    if(NOT CURV2D_PRIMARY_TARGET)
        set(CURV2D_PRIMARY_TARGET curv2d_shared)
    endif()
endif()

if(NOT CURV2D_PRIMARY_TARGET)
    message(FATAL_ERROR "Enable at least one of CURV2D_BUILD_STATIC / CURV2D_BUILD_SHARED")
endif()

# A convenient generic alias used by tests/examples (prefers the static lib).
add_library(curv2d::curv2d ALIAS ${CURV2D_PRIMARY_TARGET})

# ---- Tests -----------------------------------------------------------------
if(CURV2D_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---- Examples --------------------------------------------------------------
if(CURV2D_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# ---- Micro-benchmark -------------------------------------------------------
if(CURV2D_BUILD_BENCH AND NOT EMSCRIPTEN)
    add_subdirectory(bench)
endif()

# ---- WebAssembly binding ---------------------------------------------------
if(EMSCRIPTEN)
    add_subdirectory(bindings/wasm)
endif()

# ---- Install ---------------------------------------------------------------
include(GNUInstallDirs)

set(CURV2D_INSTALL_TARGETS "")
if(CURV2D_BUILD_STATIC)
    list(APPEND CURV2D_INSTALL_TARGETS curv2d_static)
endif()
if(CURV2D_BUILD_SHARED)
    list(APPEND CURV2D_INSTALL_TARGETS curv2d_shared)
endif()

install(TARGETS ${CURV2D_INSTALL_TARGETS}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY include/curv2d DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
