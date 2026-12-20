# Example programs.

set(CURV2D_EXAMPLE_WARNINGS "")
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    set(CURV2D_EXAMPLE_WARNINGS -Wall -Wextra -Wpedantic)
endif()

add_executable(basic_circle basic_circle.c)
target_link_libraries(basic_circle PRIVATE curv2d::curv2d)
target_compile_options(basic_circle PRIVATE ${CURV2D_EXAMPLE_WARNINGS})
