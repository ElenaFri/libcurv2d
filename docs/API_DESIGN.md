# libcurv2d — Public API reference

> **Scope.** The C public interface. The headers under `include/curv2d/` are the
> normative declarations and carry the per-function contracts; this document
> gives the semantics, conventions and rationale behind them. The implementation
> lives under `src/` (never installed); the WebAssembly binding lives under
> `bindings/wasm/`.

---

## 1. Design goals and key decisions

1. **Mathematical correctness first.** A wrong coordinate is worse than a slow one.
2. **Portability.** Standard C17, ISO C only, no compiler or OS extensions in
   the core. `double` everywhere for geometry.
3. **No forced allocation on the hot path.** Sampling can always write into a
   caller-owned buffer; library-managed allocation is a convenience, never
   imposed.
4. **Explicit memory ownership** (§9): for every function it is unambiguous who
   allocates and who frees.
5. **Separation of concerns.** The curve math knows nothing about rendering, the
   spirograph application, or JavaScript.
6. **Small, coherent, stable surface.** Few types, consistent naming, opaque
   handles.
7. **No silent failure.** One consistent error mechanism; non-finite results are
   surfaced, never hidden.
8. **Exact vs estimated, always distinguished.** Where the library reports a
   geometric property (closure, bounding box, period), it states whether the
   result is an exact analytic value or a numerical estimate.

| Decision | Choice | Rationale |
| --- | --- | --- |
| Curve object | Opaque handle `curv2d_curve_t *`, heap-allocated, **immutable** after creation | Encapsulation, ABI stability, generic dispatch; created once, reused across frames |
| Parameters | Public POD structs, stack-initialisable | Ergonomic, zero-allocation input; usable from bindings |
| Constructors | Return `curv2d_status_t` + `curv2d_curve_t **out_curve`; on error `*out_curve == NULL` | One uniform calling convention |
| Point buffers | **Dual mode**: caller-provided or library-allocated | The animation hot path avoids per-frame allocation |
| Errors | Every fallible function returns `curv2d_status_t` | One consistent mechanism |
| Trochoid closure | Not auto-detected from float ratios (reported `UNKNOWN`); explicit integer-ratio helper instead (§8.3) | A `double` ratio cannot be reliably classified as rational |
| Global state | **None** | Trivially thread-safe, reproducible |

---

## 2. Layout and conventions

Headers under `include/curv2d/`:

| Header | Responsibility |
| --- | --- |
| `curv2d.h` | Umbrella: version macros / `curv2d_version_string()`; includes every shipped header |
| `types.h` | `curv2d_point_t`, `curv2d_interval_t`, `curv2d_status_t` (+ `curv2d_status_string`), `curv2d_curve_type_t`, `curv2d_closure_t` |
| `curve.h` | Opaque `curv2d_curve_t`, evaluation, introspection, destruction, sampling |
| `circle.h` / `ellipse.h` / `trochoid.h` / `spiral.h` | Per-family params structs + constructors + read-back (cycloid and period helpers in `trochoid.h`) |
| `transform.h` | `curv2d_affine_t`, builders, transformed-curve decorator |
| `bounds.h` | `curv2d_bounds_t`, exact / sampled bounding boxes |

Naming: every public symbol is `curv2d_`-prefixed; types end in `_t`; parameter
structs are `curv2d_<family>_params_t`; enum constants are `CURV2D_`-prefixed
upper case; constructors are `curv2d_<family>_create`; generic operations are
`curv2d_curve_<verb>`. Functions that allocate (`_create`, `_sample_alloc`) are
always paired with a release function (`curv2d_curve_destroy`,
`curv2d_point_buffer_free`). All headers wrap declarations in `extern "C"`.

Versioning: `CURV2D_VERSION_{MAJOR,MINOR,PATCH}` and `curv2d_version_string()`.
While the major version is `0` the API may change; `1.0.0` freezes it.

---

## 3. Fundamental types (`curv2d/types.h`)

- `curv2d_point_t` — plain `{x, y}` value. An array of points is layout-compatible
  with `double[2n]`, so bindings (WASM, FFI) reinterpret sample buffers without
  copying.
- `curv2d_interval_t` — closed interval `[t_min, t_max]`. Used both for a curve's
  *suggested* domain and for a caller's *sampling* interval — two distinct
  concepts (§6).
- `curv2d_curve_type_t` — family tag; values are only ever appended, never
  renumbered.
- `curv2d_closure_t` — tri-state: closure is an exact analytic property, but the
  library does not infer rationality from floating-point ratios (§6), so it may
  also be `UNKNOWN` rather than guessed.
- `curv2d_status_t` — the single error mechanism. `CURV2D_OK == 0` (so
  `if (status)` works); values only appended. `curv2d_status_string()` returns a
  static description (never NULL, never freed).

Error reference:

| Code | Returned when |
| --- | --- |
| `CURV2D_OK` | Success (guaranteed `0`). |
| `CURV2D_ERR_NULL_POINTER` | A required pointer argument is NULL. `out_points` may be NULL only for a `capacity == 0` sizing query (§7.2). |
| `CURV2D_ERR_INVALID_PARAM` | Structurally invalid argument: `count == 0` (BY_COUNT); `step <= 0`, `t_end < t_start`, non-finite `t_start`/`t_end`/`step`, unknown `mode` (BY_STEP). |
| `CURV2D_ERR_DOMAIN` | Geometrically invalid parameter: `r <= 0`, `a <= 0`, `b <= 0`, trochoid `R <= 0` / `r <= 0` / `d < 0`, spiral `b == 0`, log-spiral `a <= 0`, `theta_min > theta_max`, or any non-finite geometric parameter. |
| `CURV2D_ERR_BUFFER_TOO_SMALL` | `capacity` < required count: `*out_count` receives the required count; `out_points` is not modified. |
| `CURV2D_ERR_NON_FINITE` | A computed coordinate is NaN or Inf — always surfaced. `evaluate`: `*out_point` not written; `sample`: the finite prefix is kept (§7.3); `sample_alloc`: freed and zeroed (§7.4). |
| `CURV2D_ERR_OVERFLOW` | A count or byte-size computation would overflow `size_t`; checked before any `double` → `size_t` cast. |
| `CURV2D_ERR_ALLOC` | A library-managed allocation failed (`_create`, `_sample_alloc`). |
| `CURV2D_ERR_TYPE_MISMATCH` | A per-family `_get_params` accessor was called on another family's curve. |
| `CURV2D_ERR_UNSUPPORTED` | `curv2d_curve_bounds_exact` on a family without a closed-form AABB (trochoids, spirals). |

---

## 4. The generic curve interface (`curv2d/curve.h`)

`curv2d_curve_t` is **opaque** (defined in `src/`, never exposed, never
stack-allocatable) and **immutable**: there are no setters — destroy and
recreate to change a parameter (cheap: one small allocation). Immutability is
what makes concurrent evaluation safe (§9).

- `curv2d_curve_evaluate(curve, t, out_point)` — defined for every finite real
  `t`, never clamped to `suggested_domain`; partial arcs and extra windings are
  first-class use cases (§6).
- `curv2d_curve_get_info` / `curv2d_curve_type` / `curv2d_curve_suggested_domain`
  — introspection. `suggested_domain` is a convenience default, **never** a
  constraint.
- `curv2d_curve_destroy` — releases a curve; NULL-safe. Every non-NULL handle is
  released by exactly one `destroy`.

---

## 5. Curve families

All constructors share one shape:
`curv2d_status_t curv2d_<family>_create(const curv2d_<family>_params_t *params, curv2d_curve_t **out_curve)`.
They validate eagerly (including `isfinite()` on every geometric `double`),
copy the params (the caller keeps its struct), and on error set
`*out_curve = NULL`. Each family also has a symmetric
`curv2d_<family>_get_params` read-back returning the **base shape** parameters
(never the curve's affine transform), or `CURV2D_ERR_TYPE_MISMATCH` on another
family's curve.

| Family | Raw point formula | Constraints | Suggested domain | Closure |
| --- | --- | --- | --- | --- |
| Circle | `x = cx + r·cos t`, `y = cy + r·sin t` | `r > 0` | `[0, 2π]` | `CLOSED` |
| Ellipse | `x = cx + a·cos t`, `y = cy + b·sin t` | `a, b > 0` | `[0, 2π]` | `CLOSED` |
| Hypotrochoid | `x = (R−r)·cos t + d·cos(kt)`, `y = (R−r)·sin t − d·sin(kt)`, `k = (R−r)/r` | `R > 0`, `r > 0`, `d ≥ 0` | `[0, 2π]` | `UNKNOWN` |
| Epitrochoid | `x = (R+r)·cos t − d·cos(kt)`, `y = (R+r)·sin t − d·sin(kt)`, `k = (R+r)/r` | idem | `[0, 2π]` | `UNKNOWN` |
| Archimedean spiral | `ρ = a + b·θ`; `x = cx + ρ·cos θ`, `y = cy + ρ·sin θ` | `b ≠ 0`, `θmin ≤ θmax` | `[θmin, θmax]` | `OPEN` |
| Logarithmic spiral | `ρ = a·exp(b·θ)`; `x`, `y` as above | idem + `a > 0` | `[θmin, θmax]` | `OPEN` |

Notes:

- Trochoids describe a pen at distance `d` from the centre of a circle of radius
  `r` rolling inside (hypo) or outside (epi) a fixed circle of radius `R` — the
  spirograph curves. `r > 0` is validated, so the `k` ratio is always defined.
- **Cycloids** are the `d == r` special case:
  `curv2d_hypocycloid_create` / `curv2d_epitrochoid_create` take only
  `{R, r}` and produce a trochoid-family curve (name `"hypocycloid"` /
  `"epicycloid"`, read back with `d == r`).
- Spirals have no canonical parameter range, so the caller-supplied
  `[θmin, θmax]` becomes the suggested domain. A large `θ` can overflow `ρ` to a
  non-finite value, surfaced as `CURV2D_ERR_NON_FINITE`.

---

## 6. Evaluation domain, closure, sampling interval

Three distinct concepts, kept separate:

1. **Evaluation** is defined for every real `t`; no interval is ever enforced.
2. **Closure** is analytic: a trochoid closes **iff** `R : r` is rational — if
   `R/r = p/q` in lowest terms, one full pattern covers `t ∈ [0, 2πq]` (for
   integer `R, r`: `2π·r/gcd(R, r)`). v1 does not classify `double` ratios, so
   closure is reported `UNKNOWN`; a caller that knows the integer ratio uses
   `curv2d_trochoid_period_rational` (§8.3).
3. **The sampling interval** is always the caller's choice, independent of both.

---

## 7. Sampling

One generic, family-agnostic engine: `curv2d_sample_count`,
`curv2d_curve_sample`, `curv2d_curve_sample_alloc` all compute the point count
through the same helper and the same validation, so their counts and statuses
agree **exactly** — a buffer sized from `curv2d_sample_count` is always exactly
large enough.

### 7.1 Conventions

**BY_COUNT — exactly `count` points over `[t_start, t_end]`, endpoints
included.** `count >= 1` (`0` → `CURV2D_ERR_INVALID_PARAM`), `t_start`/`t_end`
finite. `t_0 = t_start` and `t_{count-1} = t_end` are pinned **exactly**; interior
points use the hoisted stride
`t_i = t_start + i·((t_end − t_start)/(count − 1))`, within one ulp of the naive
formula. Descending intervals are allowed; `t_end == t_start` yields `count`
coincident points. BY_COUNT never overflows.

**BY_STEP — points at `t_start + i·step`, never exceeding `t_end`.** `step > 0`
finite, `t_end >= t_start`. With `ratio = (t_end − t_start)/step`: a `ratio`
within `1e-9·max(1, |ratio|)` of an integer is snapped to it (`round`, so the
result never depends on the rounding mode), then
`count = floor(snapped) + 1` — compared against `min(SIZE_MAX, 2^53)` **before**
any `double` → `size_t` cast (`CURV2D_ERR_OVERFLOW` otherwise). The final point
is clamped to `t_end`. A non-dividing step drops the tail: `[0, 1]` step `0.3` →
`{0, .3, .6, .9}` (`t_end` is *not* a sample); a dividing step includes it:
step `0.25` → `{0, .25, .5, .75, 1}`.

### 7.2 Buffer sizing

`curv2d_sample_count(params, out_count)` computes the count without touching any
curve. `curv2d_curve_sample` with `capacity == 0` is an explicit sizing query
(`out_points` may then be NULL), answered with `CURV2D_ERR_BUFFER_TOO_SMALL` and
the required count in `*out_count`.

### 7.3 Caller-provided buffer — the hot path

`curv2d_curve_sample` never allocates and never writes past `capacity − 1`. On
`CURV2D_ERR_NON_FINITE` it keeps a documented **partial result**: it stops at
the first non-finite coordinate and `*out_count` holds the finite prefix length
(`out_points[0 .. *out_count-1]` are valid) — the single-pass behaviour that
keeps this path allocation-free.

### 7.4 Library-managed buffer — the convenience

`curv2d_curve_sample_alloc` allocates exactly the needed buffer (byte size
overflow-checked) and is **all-or-nothing**: on any failure the buffer is freed
and `*out_buffer` zeroed, so the caller never owns a partial allocation. Use
mode 7.3 when you want the valid prefix of a curve with a non-finite point.
Release with `curv2d_point_buffer_free` (idempotent, NULL-safe).

### 7.5 Typical animation loop

```c
curv2d_hypotrochoid_params_t hp = { .R = 5.0, .r = 3.0, .d = 2.0 };
curv2d_curve_t *curve = NULL;
curv2d_hypotrochoid_create(&hp, &curve);

/* The caller decides the windings explicitly (closure is UNKNOWN, by design). */
curv2d_sample_params_t p = {
    .mode = CURV2D_SAMPLE_BY_COUNT,
    .t_start = 0.0, .t_end = 2.0 * M_PI * 3.0,  /* 3 base revolutions */
    .count = 1000,
};

size_t needed = 0;
curv2d_sample_count(&p, &needed);
curv2d_point_t *buf = malloc(needed * sizeof *buf);  /* once */

for (int frame = 0; frame < N; ++frame) {
    size_t n = 0;
    curv2d_curve_sample(curve, &p, buf, needed, &n);
    /* ... hand buf/n to the renderer ... */
}

free(buf);
curv2d_curve_destroy(curve);
```

---

## 8. Transforms, bounding boxes, period

### 8.1 Affine transforms (`curv2d/transform.h`)

`curv2d_affine_t` is a 6-coefficient affine matrix with pure-value builders:
`identity`, `translation`, `rotation`, `scaling`, and `multiply(a, b)` (applies
`b` first, then `a`). Since curves are immutable, transforms use a **decorator**:
`curv2d_curve_transformed_create(base, m, out_curve)` returns a new, independent
curve applying `m` after evaluation and after any transform already on `base`
(composition: `m · base_transform`). The base curve keeps its own lifetime; a
composed transform that is exactly the identity folds back to the untransformed
fast path.

### 8.2 Bounding boxes (`curv2d/bounds.h`)

Two clearly separated functions (goal 8), both reporting in **output space**
(the curve's affine transform applied):

- `curv2d_curve_bounds_exact` — analytic, transform-aware AABB: circle
  `[X0 ± r·√(m00²+m01²)] × [Y0 ± r·√(m10²+m11²)]`; ellipse
  `√((m00·a)² + (m01·b)²)` etc.; `CURV2D_ERR_UNSUPPORTED` for trochoids and
  spirals.
- `curv2d_curve_bounds_sampled` — numerical estimate using the sampling
  conventions of §7; `CURV2D_ERR_NON_FINITE` if any sampled point is non-finite.

### 8.3 Integer-ratio period (`curv2d/trochoid.h`)

`curv2d_trochoid_period_rational(R_int, r_int, out_domain, out_closure)` — for
integer gear counts (a real spirograph), returns the exact closing domain
`t ∈ [0, 2π·r/gcd(R, r)]` and `CURV2D_CLOSURE_CLOSED` (either output pointer may
be NULL, but not both). This is the spirograph entry point.

---

## 9. Threading and memory ownership

No global mutable state. A curve is immutable, so multiple threads may evaluate
or sample the **same** curve concurrently, provided each thread uses its own
output buffer. `curv2d_curve_destroy` must not race with concurrent use of that
curve.

| Function | Allocates? | Who frees | Release function |
| --- | --- | --- | --- |
| `curv2d_<family>_create`, `curv2d_curve_transformed_create` | one curve handle | caller | `curv2d_curve_destroy` |
| `curv2d_curve_sample` | no (caller buffer) | caller owns buffer | — |
| `curv2d_curve_sample_alloc` | point buffer | caller | `curv2d_point_buffer_free` |
| `curv2d_status_string` / `curv2d_version_string` | no (static) | — | must **not** be freed |

---

## 10. Numerical robustness policy

- **Validation at the boundary.** Every public entry point checks pointers for
  NULL and every geometry-bound `double` with `isfinite()`.
- **No division by zero by construction.** Trochoid constructors reject `r == 0`;
  the `(R∓r)/r` ratio is always defined.
- **Degenerate curves rejected** (`r <= 0`, `a <= 0`, …) at construction, never
  at evaluation time.
- **Non-finite results surfaced, never hidden**: `CURV2D_ERR_NON_FINITE` with
  documented per-function behaviour.
- **No `errno`-style state.** Status is always returned.
- **Sampling fast path (trig recurrence).** For the trig families (circle,
  ellipse, hypotrochoid, epitrochoid) on uniform grids whose parameters stay
  within `|t| <= 4096`, `curv2d_curve_sample` advances the `(cos, sin)` pairs
  with the angle-addition theorem instead of calling libm per point,
  re-anchoring with exact evaluations every 64 samples. Interior points may
  therefore deviate from a direct `curv2d_curve_evaluate` at the same parameter
  by at most ~1e-13 relative (segment drift ~64·eps plus the grid's own ulp
  wobble); endpoints remain exact and the partial-result contract is unchanged.
  Outside that regime (spiral families, extreme parameter grids) the reference
  per-point path is used. A dedicated regression test compares every sampled
  point against direct evaluation.

---

## 11. WebAssembly binding

The core stays free of any Emscripten/browser concern. `bindings/wasm/` adds a
thin C shim plus an ES-module wrapper: `curv2d_point_t` is
`Float64Array`-compatible, so sampled buffers are read zero-copy from WASM
linear memory, and animation loops use the wrapper's reusable `Sampler`.
See [`bindings/wasm/README.md`](../bindings/wasm/README.md).

---

## 12. Reserved and future work

- **Adaptive sampling** (`CURV2D_SAMPLE_ADAPTIVE`) — the one optional feature
  left from the original specification; needs an error-metric definition and an
  output-count determinism story (which interacts with predictable buffer
  sizing).
- **Custom allocator hook** for `_sample_alloc` / constructors (arena embedding)
  — deferred; dual-mode sampling already covers the hot path.
- **New curve families** (Lissajous, roses, …) — new headers + appended enum
  values; no existing public symbol changes.
