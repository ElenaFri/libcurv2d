# Micro-benchmark for the sampling engine. Built only on explicit request
# (-DCURV2D_BUILD_BENCH=ON) and NOT registered with CTest: it is a
# before/after measurement tool, not a pass/fail test.

add_executable(bench_sampling bench_sampling.c)
target_link_libraries(bench_sampling PRIVATE curv2d::curv2d)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    target_compile_options(bench_sampling PRIVATE -Wall -Wextra -Wpedantic)
endif()
