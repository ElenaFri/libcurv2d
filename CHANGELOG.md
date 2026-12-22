# Changelog

Notable changes to this project are documented here. While the major version is
`0` the API may change (see docs/API_DESIGN.md §2); `1.0.0` will freeze it.

## [0.1.0] — 2026-12-22

First release: feature-complete against the public API specification.

### Added

- Curve families: **circle**, **ellipse**, **hypotrochoid**, **epitrochoid**,
  **hypocycloid** and **epicycloid** (the trochoid `d == r` case), and
  **Archimedean** / **logarithmic spirals** — all immutable opaque curves
  created from validated POD parameter structs, with per-family parameter
  read-back.
- Generic interface: evaluation for any real `t`, introspection
  (type, name, suggested domain, closure), destruction.
- Dual-mode sampling: caller-provided buffer (with a documented partial result
  on non-finite data) or library-allocated; deterministic `BY_COUNT` / `BY_STEP`
  conventions with overflow-safe counts; a fast trigonometric-recurrence batch
  path for the trig families (5-6x faster than per-point evaluation).
- Affine transform decorator (translation, rotation, scaling, composition),
  exact transform-aware **and** sampled bounding boxes, and
  `curv2d_trochoid_period_rational`: the exact closing domain for integer gear
  ratios.
- WebAssembly binding: ES-module wrapper, reusable zero-copy `Sampler` for
  animation loops, Node smoke test and canvas demo — built and tested in CI.
- CTest suite (11 executables); GCC/Clang build matrix, ASan/UBSan and
  coverage jobs in CI; sampling micro-benchmark (`CURV2D_BUILD_BENCH`).
