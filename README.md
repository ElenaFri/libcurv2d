# libcurv2d

[![codecov](https://codecov.io/gh/ElenaFri/libcurv2d/branch/main/graph/badge.svg)](https://codecov.io/gh/ElenaFri/libcurv2d)

`libcurv2d` is a lightweight, portable C17 library to generate, evaluate and
sample 2D parametric curves. A pure math engine with no graphical dependencies.

**Features**

- Curve families: **circle**, **ellipse**, **hypotrochoid**, **epitrochoid**,
  **hypocycloid**, **epicycloid** (trochoid `d == r` case), **Archimedean** and
  **logarithmic spirals**.
- Immutable opaque curves; evaluation for any real `t`; per-family parameter
  read-back.
- Dual-mode sampling — caller buffer or library-allocated — with a fast
  trig-recurrence batch path (5-6× faster than per-point evaluation).
- **Affine transform** decorator, **bounding boxes** (exact + sampled), and an
  exact integer-ratio period helper for trochoids.
- A **WebAssembly binding** with a reusable zero-copy sampler for animation.
- CTest suite (11 executables); GCC/Clang + ASan/UBSan + coverage in CI.

## Dependencies

Runtime: none beyond the C standard library (`libm`). Build: any recent
**GCC** or **Clang**, **CMake** >= 3.16, **Ninja** or Make; optionally
**Emscripten** for the WASM build.

## Build & test

```sh
cmake -S . -B build          # static + shared libs by default
cmake --build build
ctest --test-dir build --output-on-failure
```

Build options (all `ON` except the last two): `CURV2D_BUILD_STATIC`,
`CURV2D_BUILD_SHARED`, `CURV2D_BUILD_TESTS`, `CURV2D_BUILD_EXAMPLES`,
`CURV2D_ENABLE_WARNINGS`, `CURV2D_WARNINGS_AS_ERRORS` (`OFF`),
`CURV2D_BUILD_BENCH` (`OFF`, a sampling micro-benchmark, not run by CTest).

WebAssembly:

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
[`examples/hypotrochoid.c`](examples/hypotrochoid.c),
[`examples/logarithmic_spiral.c`](examples/logarithmic_spiral.c).

## Documentation

[`docs/API_DESIGN.md`](docs/API_DESIGN.md) — the public API reference: design
goals, types and error codes, per-family semantics, sampling conventions,
numerical robustness policy. For the WebAssembly binding see
[`bindings/wasm/README.md`](bindings/wasm/README.md).
