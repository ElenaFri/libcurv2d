# Example programs.

set(CURV2D_EXAMPLE_WARNINGS "")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    set(CURV2D_EXAMPLE_WARNINGS -Wall -Wextra -Wpedantic)
endif()

foreach(example basic_circle hypotrochoid logarithmic_spiral)
    add_executable(${example} ${example}.c)
    target_link_libraries(${example} PRIVATE curv2d::curv2d)
    target_compile_options(${example} PRIVATE ${CURV2D_EXAMPLE_WARNINGS})
endforeach()
