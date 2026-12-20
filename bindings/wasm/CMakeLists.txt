# WebAssembly binding. Configured only under Emscripten (guarded by the
# top-level CMakeLists via `if(EMSCRIPTEN)`).

add_executable(curv2d_wasm curv2d_wasm.c)
target_link_libraries(curv2d_wasm PRIVATE curv2d_static)

# Emit an ES module: curv2d_wasm.mjs (+ curv2d_wasm.wasm).
set_target_properties(curv2d_wasm PROPERTIES
    OUTPUT_NAME curv2d_wasm
    SUFFIX ".mjs")

target_link_options(curv2d_wasm PRIVATE
    "--no-entry"
    "-sMODULARIZE=1"
    "-sEXPORT_ES6=1"
    "-sEXPORT_NAME=createCurv2dModule"
    "-sALLOW_MEMORY_GROWTH=1"
    "-sEXPORTED_FUNCTIONS=_malloc,_free"
    "-sEXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString,getValue,setValue,HEAPF64,HEAPU32"
    "-sENVIRONMENT=web,worker,node")

# Place the hand-written wrapper and smoke test next to the generated module so
# their relative imports resolve (used by the CI node smoke test).
configure_file(curv2d.mjs     ${CMAKE_CURRENT_BINARY_DIR}/curv2d.mjs     COPYONLY)
configure_file(test_smoke.mjs ${CMAKE_CURRENT_BINARY_DIR}/test_smoke.mjs COPYONLY)
