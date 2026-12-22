# Unit tests, registered with CTest. Each test is a standalone executable that
# returns 0 on success.

set(CURV2D_TEST_WARNINGS "")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    set(CURV2D_TEST_WARNINGS -Wall -Wextra -Wpedantic)
endif()

set(CURV2D_TESTS
    test_version
    test_status
    test_circle
    test_ellipse
    test_trochoid
    test_spiral
    test_transform
    test_bounds
    test_params
    test_alloc
    test_sampling)

foreach(test_name ${CURV2D_TESTS})
    add_executable(${test_name} ${test_name}.c)
    target_link_libraries(${test_name} PRIVATE curv2d::curv2d)
    target_compile_options(${test_name} PRIVATE ${CURV2D_TEST_WARNINGS})
    # Coverage link flags are inherited automatically from the library target.
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
