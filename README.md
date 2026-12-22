# libcurv2d

[![codecov](https://codecov.io/gh/ElenaFri/libcurv2d/branch/main/graph/badge.svg)](https://codecov.io/gh/ElenaFri/libcurv2d)

<!--
  Coverage badge is produced by the CI `coverage` job (see
  .github/workflows/ci.yml), which uploads a gcovr report to Codecov.
  For the badge to render, enable the repository on https://codecov.io and add
  a CODECOV_TOKEN repository secret (recommended, and required for private repos).
-->

`libcurv2d` is a lightweight, portable C17 library to generate, evaluate and
sample 2D parametric curves (circles, ellipses, trochoids, cycloids and
spirals). It is a pure math engine with no graphical dependencies.

**Status:** feature-complete against the specification. Includes the core types,
error handling, the generic opaque curve interface, the **circle**, **ellipse**,
**hypotrochoid**, **epitrochoid**, **hypocycloid**, **epicycloid**, and
**Archimedean / logarithmic spiral** families, fixed-count/fixed-step sampling,
parameter read-back, **affine transforms**, **bounding boxes** (exact + sampled),
a CTest suite, and a **WebAssembly binding**. The only optional item left is
adaptive sampling (listed as future work in the spec).

## Dependencies

Runtime: none beyond the C standard library (`libm`).

Development tools to install:

- A C17 compiler — **GCC** or **Clang**
- **CMake** >= 3.16
- A build backend — **Ninja** or **Make**
- Optional: **Emscripten** (WASM), **Valgrind** (leak checks)

```sh
# Debian/Ubuntu
sudo apt install build-essential clang cmake ninja-build

# Fedora
sudo dnf install gcc clang cmake ninja-build

# openSUSE
sudo zypper install gcc clang cmake ninja
```

## Build & test

```sh
cmake -S . -B build          # builds static + shared libs by default
cmake --build build
ctest --test-dir build --output-on-failure
./build/examples/basic_circle
```

Build options (all `ON` except the last two): `CURV2D_BUILD_STATIC`,
`CURV2D_BUILD_SHARED`, `CURV2D_BUILD_TESTS`, `CURV2D_BUILD_EXAMPLES`,
`CURV2D_ENABLE_WARNINGS`, `CURV2D_WARNINGS_AS_ERRORS` (`OFF`), and
`CURV2D_BUILD_BENCH` (`OFF`) — a sampling micro-benchmark for before/after
performance comparisons, not run by CTest.

WebAssembly: an Emscripten build produces a WASM module plus a JavaScript
binding (see [`bindings/wasm/`](bindings/wasm/README.md)):

```sh
emcmake cmake -S . -B build-wasm && cmake --build build-wasm
node build-wasm/bindings/wasm/test_smoke.mjs
```

## Usage

```c
#include <curv2d/curv2d.h>

curv2d_circle_params_t params = { .cx = 0.0, .cy = 0.0, .r = 1.0 };
curv2d_curve_t *curve = NULL;
if (curv2d_circle_create(&params, &curve) != CURV2D_OK) { /* handle error */ }

curv2d_sample_params_t sp = {
    .mode = CURV2D_SAMPLE_BY_COUNT,
    .t_start = 0.0, .t_end = 6.283185307179586, .count = 64,
};

curv2d_point_buffer_t buffer;
if (curv2d_curve_sample_alloc(curve, &sp, &buffer) == CURV2D_OK) {
    /* use buffer.points[0 .. buffer.count-1] */
    curv2d_point_buffer_free(&buffer);
}
curv2d_curve_destroy(curve);
```

Examples: [`examples/basic_circle.c`](examples/basic_circle.c),
[`examples/hypotrochoid.c`](examples/hypotrochoid.c) and
[`examples/logarithmic_spiral.c`](examples/logarithmic_spiral.c).

## Documentation

[`docs/API_DESIGN.md`](docs/API_DESIGN.md) — the authoritative public API design
(types, error handling, memory ownership, sampling model, full API appendix).
