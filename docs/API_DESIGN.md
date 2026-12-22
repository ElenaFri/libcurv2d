# libcurv2d — Public API Design

> **Status:** **Validated for milestone 1 (r4).** The milestone-1 public surface
> (§16) is frozen and is the contract the implementation must follow exactly.
> Symbols tagged `[reserved]` are *not* part of milestone 1 and may still change.
>
> **Scope:** the C public interface (headers under `include/curv2d/`). The
> internal implementation layout, the WebAssembly binding and the test strategy
> are only sketched where they influence public API decisions.

### Revision history

- **r4 (current).** Final pre-implementation pass, validated for milestone 1:
  `capacity == 0` with `out_points == NULL` is an explicit sizing query
  (`CURV2D_ERR_BUFFER_TOO_SMALL` + required size in `out_count`); BY_STEP
  numerical tolerance `CURV2D_SAMPLE_EPS` documented and the `double`→`size_t`
  conversion made overflow-safe (checked before the cast, with
  `CURV2D_SAMPLE_MAX_COUNT_D`); `curv2d_curve_sample` now allows a documented
  **partial result** on `CURV2D_ERR_NON_FINITE` (single pass, `out_count` = finite
  prefix) while `curv2d_curve_sample_alloc` stays all-or-nothing; umbrella header
  includes only milestone-available headers.
- **r3.** Pre-freeze pass: precise buffer-capacity / memory-safety
  contract for sampling; fully specified BY_STEP rule (including the
  non-dividing case, exact-division snapping and overflow); explicit guarantee
  that `curv2d_sample_count` matches the samplers exactly; completed error
  nomenclature (`CURV2D_ERR_OVERFLOW`, `CURV2D_ERR_TYPE_MISMATCH`, per-error
  reference table); documented parametric domains per family; added a
  consolidated public-API appendix (§16). Scope unchanged — transforms and
  bounding boxes remain out of milestone 1.
- **r2.** Incorporated review feedback: constructors return
  `curv2d_status_t` with an out-parameter and take a **public parameter struct**;
  trochoid closure is *not* auto-detected from floating-point ratios in v1;
  sampling conventions pinned down (BY_COUNT includes both endpoints, BY_STEP
  never exceeds the bound); closure expressed as an exact analytic tri-state;
  anticipated extensions (affine transforms, bounding boxes, new families,
  period detection) added, with exact analytic results distinguished from
  numerical estimates.
- **r1.** Initial proposal.

---

## 1. Design goals and constraints

1. **Mathematical correctness first.** A wrong coordinate is worse than a slow one.
2. **Portability.** Standard C17, ISO C only, no compiler extensions, no OS or
   browser APIs in the core. `double` everywhere for geometry.
3. **No forced allocation on the hot path.** Callers who recompute curves every
   animation frame must be able to reuse their own point buffers. Library-managed
   allocation is offered as a convenience, never imposed on sampling.
4. **Explicit memory ownership.** For every function it is unambiguous who
   allocates and who frees.
5. **Separation of concerns.** The curve math knows nothing about rendering, the
   spirograph application, or JavaScript.
6. **Small, coherent, stable public surface.** Few types, consistent naming,
   opaque handles where encapsulation helps.
7. **No silent failure.** Invalid configurations are rejected through one
   consistent error-reporting mechanism.
8. **Exact vs estimated, always distinguished.** Where the library reports a
   geometric property (closure, bounding box, period), it states whether the
   result is an exact analytic value or a numerical estimate.

### 1.1 Key architectural decisions (summary)

| Decision | Choice | Rationale |
| --- | --- | --- |
| Curve object representation | **Opaque handle** `curv2d_curve_t *`, heap-allocated by the library. Internal structs never exposed, never stack-allocatable. | Encapsulation, ABI stability, generic dispatch. Created once, reused across many frames, so its allocation is not the hot path. |
| Curve parameters | **Public POD structs** (`curv2d_circle_params_t`, …), stack-initialisable by the caller. | Ergonomic, zero-allocation construction input; forward-compatible; usable from bindings. |
| Constructor signature | Return `curv2d_status_t`; take `const …_params_t *` plus `curv2d_curve_t **out_curve`. On error `*out_curve == NULL`. | One uniform calling convention across the whole API. |
| Point buffers (sampling) | **Dual mode**: caller-provided buffer *or* library-allocated. | The animation hot path must avoid per-frame allocation; convenience allocation is still available. |
| Error reporting | Every fallible function returns `curv2d_status_t`. | One consistent mechanism. |
| Floating point | `double` throughout. | Required; sufficient precision. |
| Trochoid closure | **Not auto-detected** from float ratios in v1; reported as `UNKNOWN`. | A `double` ratio cannot be reliably classified as rational. Closure detection is reserved for a future explicit API. |
| Global state | **None.** Curves immutable after creation. | Trivially thread-safe, reproducible. |

---

## 2. Header layout and naming conventions

### 2.1 Headers

Public headers live under `include/curv2d/` so includes read as
`#include <curv2d/curve.h>`.

| Header | Responsibility |
| --- | --- |
| `curv2d/curv2d.h` | Umbrella header: exposes version macros/function and includes **only the headers that exist in the current milestone** (see below). |
| `curv2d/types.h` | Fundamental value types and enums: `curv2d_point_t`, `curv2d_interval_t`, `curv2d_status_t`, `curv2d_curve_type_t`, `curv2d_closure_t`. |
| `curv2d/curve.h` | Generic curve interface: opaque `curv2d_curve_t`, evaluation, sampling, introspection, destruction. |
| `curv2d/circle.h` | `curv2d_circle_params_t` + circle constructor. |
| `curv2d/ellipse.h` | `curv2d_ellipse_params_t` + ellipse constructor. |
| `curv2d/trochoid.h` | Hypotrochoid / epitrochoid params + constructors (cycloid convenience still reserved). |
| `curv2d/spiral.h` | Archimedean / logarithmic spiral params + constructors. |
| `curv2d/transform.h` | `curv2d_affine_t`, affine builders, and the transformed-curve decorator. |
| `curv2d/bounds.h` | `curv2d_bounds_t` and exact / sampled bounding-box functions. |

**Umbrella include policy.** `curv2d/curv2d.h` only `#include`s headers that are
actually shipped. It currently includes `types.h`, `curve.h`, `circle.h`,
`ellipse.h`, `trochoid.h`, `spiral.h`, `transform.h` and `bounds.h`. This keeps
`#include <curv2d/curv2d.h>` from ever referring to a non-existent header.

Internal implementation details (dispatch tables, per-curve state, numeric
helpers) live under `src/` and are **never** installed.

### 2.2 Naming rules

- Every public symbol is prefixed `curv2d_`.
- Types use a trailing `_t`: `curv2d_point_t`, `curv2d_curve_t`.
- Parameter structs are `curv2d_<family>_params_t`.
- Enum constants are `UPPER_CASE` with a `CURV2D_` prefix: `CURV2D_OK`,
  `CURV2D_CURVE_CIRCLE`.
- Constructors are `curv2d_<family>_create(...)`.
- Generic operations are `curv2d_curve_<verb>(...)`:
  `curv2d_curve_evaluate`, `curv2d_curve_sample`, `curv2d_curve_destroy`.
- Functions that allocate carry an explicit hint (`_create`, `_sample_alloc`)
  and are always paired with a release function (`curv2d_curve_destroy`,
  `curv2d_point_buffer_free`).

### 2.3 Language linkage

All public headers wrap declarations in `extern "C"` guards for C++ interop.

### 2.4 Versioning

```c
#define CURV2D_VERSION_MAJOR 0
#define CURV2D_VERSION_MINOR 1
#define CURV2D_VERSION_PATCH 0
#define CURV2D_VERSION \
    (CURV2D_VERSION_MAJOR * 10000 + CURV2D_VERSION_MINOR * 100 + CURV2D_VERSION_PATCH)

const char *curv2d_version_string(void); /* e.g. "0.1.0" */
```

While the major version is `0`, the API is unstable and may change. Reaching
`1.0.0` freezes it.

---

## 3. Fundamental types (`curv2d/types.h`)

### 3.1 Point

```c
typedef struct {
    double x;
    double y;
} curv2d_point_t;
```

A plain, copyable value type. An array of `curv2d_point_t` is layout-compatible
with a flat `double[2*n]`, so bindings (WASM, FFI) can reinterpret a buffer
without copying.

### 3.2 Parameter interval

```c
typedef struct {
    double t_min;
    double t_max;
} curv2d_interval_t;
```

A closed parameter interval `[t_min, t_max]`. Used both for a curve's *suggested*
default domain (§5.2) and for a caller's chosen sampling interval (§7) — two
distinct concepts.

### 3.3 Status / error codes

The single error-reporting mechanism. Every fallible function returns one.

```c
typedef enum {
    CURV2D_OK = 0,                /* Success. */
    CURV2D_ERR_NULL_POINTER,      /* A required pointer argument was NULL. */
    CURV2D_ERR_INVALID_PARAM,     /* Structurally invalid argument
                                     (e.g. count == 0, step <= 0, t_end < t_start
                                     in BY_STEP, non-finite t_start/t_end/step). */
    CURV2D_ERR_DOMAIN,            /* Geometrically invalid parameter
                                     (e.g. radius <= 0, r == 0 in a trochoid,
                                     non-finite geometric parameter). */
    CURV2D_ERR_BUFFER_TOO_SMALL,  /* Caller buffer capacity < required points. */
    CURV2D_ERR_NON_FINITE,        /* A computation produced NaN or Inf. */
    CURV2D_ERR_OVERFLOW,          /* A size/count computation would overflow
                                     size_t (e.g. BY_STEP with a huge range and a
                                     tiny step, or count * sizeof(point)). */
    CURV2D_ERR_ALLOC,             /* Library-managed allocation failed. */
    CURV2D_ERR_TYPE_MISMATCH,     /* A family-specific accessor was called on a
                                     curve of a different family. */
    CURV2D_ERR_UNSUPPORTED        /* Feature not implemented / not available
                                     (e.g. a reserved sampling mode). */
} curv2d_status_t;

/* Static, human-readable description. Never NULL; must not be freed.
   Returns a generic "unknown error" string for out-of-range values. */
const char *curv2d_status_string(curv2d_status_t status);
```

Semantics:

- `CURV2D_OK == 0`, so `if (status) { /* error */ }` works. Every enum value is
  stable: new codes are only ever appended, existing values never change.
- Constructors validate all parameters eagerly (including `isfinite()` on every
  geometry-bound `double`) and fail with `CURV2D_ERR_DOMAIN` /
  `CURV2D_ERR_INVALID_PARAM` rather than building a curve that later produces
  garbage.
- Evaluation/sampling may still return `CURV2D_ERR_NON_FINITE` for individually
  valid but pathological inputs (e.g. extremely large `t`). The library never
  silently returns NaN/Inf.

#### Error reference

| Code | Returned when | Example / notes |
| --- | --- | --- |
| `CURV2D_OK` | Success. | Guaranteed to be `0`. |
| `CURV2D_ERR_NULL_POINTER` | A required pointer argument is `NULL`. | `params`, `out_curve`, `out_point`, `out_count`; `out_points` when `capacity != 0` (it may be NULL for a `capacity == 0` sizing query, §8.4). |
| `CURV2D_ERR_INVALID_PARAM` | A structurally invalid, non-geometric argument. | `count == 0` (BY_COUNT); `step <= 0` or `t_end < t_start` (BY_STEP); non-finite `t_start`/`t_end`/`step`; unknown `mode`. |
| `CURV2D_ERR_DOMAIN` | A geometric parameter is mathematically invalid. | `r <= 0`, `a <= 0`, `b <= 0`, trochoid `R <= 0` / `r <= 0`, `d < 0`, or any non-finite geometric parameter. |
| `CURV2D_ERR_BUFFER_TOO_SMALL` | In `curv2d_curve_sample`, `capacity` is less than the required point count (including a `capacity == 0` sizing query). | `*out_count` is set to the required count; `out_points` is left untouched. |
| `CURV2D_ERR_NON_FINITE` | A coordinate computed during evaluation/sampling is NaN or Inf. | `curv2d_curve_evaluate`: `*out_point` not written. `curv2d_curve_sample`: a **partial** result is kept and `*out_count` is the finite-prefix length (§8.4). `curv2d_curve_sample_alloc`: buffer freed, `*out_buffer` zeroed (§8.5). |
| `CURV2D_ERR_OVERFLOW` | A point-count or byte-size computation would overflow `size_t`. | BY_STEP with `(t_end - t_start)/step + 1 > SIZE_MAX`; `count * sizeof(curv2d_point_t) > SIZE_MAX`. Guards against under-allocation. |
| `CURV2D_ERR_ALLOC` | A library-managed allocation failed. | `curv2d_<family>_create`, `curv2d_curve_sample_alloc`. |
| `CURV2D_ERR_TYPE_MISMATCH` | A family-specific accessor is called on another family's curve. | Reserved for the optional per-family parameter accessors (§6.3); not used in milestone 1. |
| `CURV2D_ERR_UNSUPPORTED` | A declared-but-unimplemented feature is requested. | Reserved sampling modes (e.g. adaptive) and reserved extension functions (§12). |

### 3.4 Curve type tag

```c
typedef enum {
    CURV2D_CURVE_CIRCLE = 0,
    CURV2D_CURVE_ELLIPSE,
    CURV2D_CURVE_HYPOTROCHOID,
    CURV2D_CURVE_EPITROCHOID,
    CURV2D_CURVE_SPIRAL
    /* New families are appended; existing values never change. */
} curv2d_curve_type_t;
```

### 3.5 Closure classification

Whether a curve forms a closed loop is an **exact analytic** property. Because v1
does not infer rationality from floating-point ratios (see §7), it may also be
*unknown*. This is expressed as a tri-state rather than a bool:

```c
typedef enum {
    CURV2D_CLOSURE_UNKNOWN = 0, /* Not determined by the library (default). */
    CURV2D_CLOSURE_OPEN,        /* Proven open over the suggested domain. */
    CURV2D_CLOSURE_CLOSED       /* Proven closed over the suggested domain. */
} curv2d_closure_t;
```

---

## 4. Parameter structs (per-family headers)

Parameter structs are **public, plain-old-data, and stack-initialisable**. They
are the sole input to constructors. Internal curve state is *not* derived from
them by aliasing — the constructor copies and validates them — so the caller
keeps full ownership of its stack struct.

```c
/* curv2d/circle.h */
typedef struct {
    double cx, cy;   /* Centre. */
    double r;        /* Radius, must be > 0. */
} curv2d_circle_params_t;

/* curv2d/ellipse.h */
typedef struct {
    double cx, cy;   /* Centre. */
    double a;        /* Semi-axis along x, must be > 0. */
    double b;        /* Semi-axis along y, must be > 0. */
} curv2d_ellipse_params_t;

/* curv2d/trochoid.h */
typedef struct {
    double R;        /* Fixed-circle radius,  must be > 0. */
    double r;        /* Rolling-circle radius, must be > 0 (and != 0). */
    double d;        /* Pen offset from rolling centre, must be >= 0. */
} curv2d_hypotrochoid_params_t;

typedef struct {
    double R, r, d;  /* Same meaning as hypotrochoid. */
} curv2d_epitrochoid_params_t;
```

Designated initialisers make construction input ergonomic and allocation-free:

```c
curv2d_hypotrochoid_params_t p = { .R = 5.0, .r = 3.0, .d = 2.0 };
```

Spiral parameter structs (both families carry the centre, the two shape
parameters `a`/`b`, and the angular range `theta_min`/`theta_max` that becomes
the suggested domain):

```c
/* curv2d/spiral.h -- rho(theta) = a + b*theta */
typedef struct {
    double cx, cy;              /* Centre. */
    double a;                   /* Radius at theta = 0. */
    double b;                   /* Radial growth per radian, must be != 0. */
    double theta_min, theta_max;/* Suggested domain, theta_min <= theta_max. */
} curv2d_spiral_archimedean_params_t;

/* curv2d/spiral.h -- rho(theta) = a*exp(b*theta) */
typedef struct {
    double cx, cy;              /* Centre. */
    double a;                   /* Scale / radius at theta = 0, must be > 0. */
    double b;                   /* Growth rate, must be != 0. */
    double theta_min, theta_max;/* Suggested domain, theta_min <= theta_max. */
} curv2d_spiral_logarithmic_params_t;
```

---

## 5. The generic curve interface (`curv2d/curve.h`)

### 5.1 Opaque handle

```c
typedef struct curv2d_curve curv2d_curve_t;
```

`curv2d_curve_t` is **opaque**: its definition lives in `src/` and is never
exposed; it cannot be stack-allocated. Callers hold only a pointer. This hides
per-family state and the dispatch mechanism, keeps the ABI stable as families
are added, and forces construction through validated constructors.

A curve is **immutable** once created: there are no setters. To change a
parameter, destroy and recreate (cheap: one small allocation). Immutability is
what makes concurrent evaluation safe (§9).

### 5.2 Introspection

```c
typedef struct {
    curv2d_curve_type_t type;             /* Which family. */
    const char         *name;             /* Static name, e.g. "hypotrochoid".
                                             Never NULL, never freed. */
    curv2d_interval_t   suggested_domain; /* A convenient DEFAULT interval over
                                             which to sample. NOT a mathematical
                                             constraint: evaluation is valid for
                                             any real t (see §6.1, §7). */
    curv2d_closure_t    closure;          /* Exact analytic closure, or UNKNOWN. */
} curv2d_curve_info_t;

curv2d_status_t curv2d_curve_get_info(const curv2d_curve_t *curve,
                                      curv2d_curve_info_t  *out_info);

/* Convenience accessors. */
curv2d_curve_type_t curv2d_curve_type(const curv2d_curve_t *curve);
curv2d_status_t     curv2d_curve_suggested_domain(const curv2d_curve_t *curve,
                                                  curv2d_interval_t    *out_domain);
```

The struct is the extensible form (new fields appended); the accessors cover the
two most common questions ergonomically.

### 5.3 Evaluation

```c
/* Evaluate the curve at parameter t, writing the point to *out_point.
   Returns CURV2D_OK, or:
     CURV2D_ERR_NULL_POINTER  if curve or out_point is NULL,
     CURV2D_ERR_NON_FINITE    if the result is not finite. */
curv2d_status_t curv2d_curve_evaluate(const curv2d_curve_t *curve,
                                      double                t,
                                      curv2d_point_t       *out_point);
```

`t` is accepted over the whole real line and is **never** clamped to
`suggested_domain`. Partial arcs and multiple windings are intentional,
first-class use cases (§7).

### 5.4 Destruction

```c
/* Releases a curve created by any curv2d_<family>_create function.
   Passing NULL is a no-op. After this call the pointer is dangling. */
void curv2d_curve_destroy(curv2d_curve_t *curve);
```

**Ownership rule:** every non-NULL `*out_curve` produced by a constructor is
released by exactly one `curv2d_curve_destroy`.

---

## 6. Curve constructors

### 6.1 Uniform constructor convention

Every constructor has the same shape:

```c
curv2d_status_t curv2d_<family>_create(const curv2d_<family>_params_t *params,
                                       curv2d_curve_t                **out_curve);
```

Contract:

- `params` and `out_curve` must be non-NULL → otherwise `CURV2D_ERR_NULL_POINTER`.
- On **success**: returns `CURV2D_OK` and `*out_curve` is a new handle.
- On **failure**: returns a specific error and sets `*out_curve = NULL`.
  (`out_curve` is always written, so the caller can rely on it.)
- `params` is copied; the caller may reuse or discard its struct immediately.

The four initial constructors:

```c
curv2d_status_t curv2d_circle_create      (const curv2d_circle_params_t       *params,
                                           curv2d_curve_t                    **out_curve);
curv2d_status_t curv2d_ellipse_create     (const curv2d_ellipse_params_t      *params,
                                           curv2d_curve_t                    **out_curve);
curv2d_status_t curv2d_hypotrochoid_create(const curv2d_hypotrochoid_params_t *params,
                                           curv2d_curve_t                    **out_curve);
curv2d_status_t curv2d_epitrochoid_create (const curv2d_epitrochoid_params_t  *params,
                                           curv2d_curve_t                    **out_curve);
```

### 6.2 Curve families

#### Circle

```
x(t) = cx + r * cos(t)
y(t) = cy + r * sin(t)
```

Constraints: `cx, cy` finite; `r` finite and `> 0`.
`suggested_domain = [0, 2π]`; `closure = CLOSED`.

#### Ellipse

```
x(t) = cx + a * cos(t)
y(t) = cy + b * sin(t)
```

Constraints: `cx, cy` finite; `a, b` finite and `> 0`.
`suggested_domain = [0, 2π]`; `closure = CLOSED`. (A circle is the `a == b`
special case; a dedicated circle type remains for clarity and cheaper eval.)

#### Hypotrochoid

```
x(t) = (R - r) cos(t) + d cos(((R - r)/r) t)
y(t) = (R - r) sin(t) - d sin(((R - r)/r) t)
```

A pen at distance `d` from the centre of a circle of radius `r` rolling *inside*
a fixed circle of radius `R`.

Constraints: `R, r, d` finite; `R > 0`; `r > 0` (guarantees the `/r` ratio is
well defined — no division by zero); `d >= 0`.
`suggested_domain = [0, 2π]` (one revolution of the base parameter);
`closure = UNKNOWN` (see §7).

#### Epitrochoid

```
x(t) = (R + r) cos(t) - d cos(((R + r)/r) t)
y(t) = (R + r) sin(t) - d sin(((R + r)/r) t)
```

Same parameters and constraints as the hypotrochoid; the rolling circle rolls
*outside* the fixed one. `suggested_domain = [0, 2π]`; `closure = UNKNOWN`.

#### Cycloids (special case, implemented)

A hypocycloid/epicycloid is the trochoid special case `d == r` (the pen sits on
the rolling circle's rim), so it is fully determined by `R` and `r`. The
convenience constructors build the trochoid with `d = r`; the resulting curve
reports type `CURV2D_CURVE_HYPOTROCHOID` / `CURV2D_CURVE_EPITROCHOID` (of which it
is a special case) with the name `"hypocycloid"` / `"epicycloid"`.

```c
typedef struct { double R, r; } curv2d_hypocycloid_params_t;
typedef struct { double R, r; } curv2d_epicycloid_params_t;

curv2d_status_t curv2d_hypocycloid_create(const curv2d_hypocycloid_params_t *params,
                                          curv2d_curve_t                   **out_curve);
curv2d_status_t curv2d_epicycloid_create (const curv2d_epicycloid_params_t  *params,
                                          curv2d_curve_t                   **out_curve);
```

#### Spirals (`curv2d/spiral.h`)

Two open spiral families, parameterised by the polar angle `theta`:

```
Archimedean:  x(theta) = cx + (a + b*theta)   * cos(theta)
              y(theta) = cy + (a + b*theta)   * sin(theta)

Logarithmic:  x(theta) = cx + (a * exp(b*theta)) * cos(theta)
              y(theta) = cy + (a * exp(b*theta)) * sin(theta)
```

Constraints: all parameters finite; `b != 0` (nonzero growth — use a circle for a
constant radius); `theta_min <= theta_max`; additionally `a > 0` for the
logarithmic spiral. Violations yield `CURV2D_ERR_DOMAIN`.

Unlike the other families, spirals have no canonical parameter range, so the
angular range is part of the parameters and becomes the `suggested_domain`.
Spirals are open: `closure = CURV2D_CLOSURE_OPEN`. Evaluation is still valid for
any real `theta`; for the logarithmic spiral a large `theta` can overflow `rho`
to a non-finite value, which is surfaced as `CURV2D_ERR_NON_FINITE`.

```c
curv2d_status_t curv2d_spiral_archimedean_create(
    const curv2d_spiral_archimedean_params_t *params, curv2d_curve_t **out_curve);
curv2d_status_t curv2d_spiral_logarithmic_create(
    const curv2d_spiral_logarithmic_params_t *params, curv2d_curve_t **out_curve);
```

### 6.3 Per-family parameter accessors (implemented)

Because parameter structs are public, each family provides a symmetric read-back,
useful for inspection and serialisation. Each returns the **base shape**
parameters (not any affine transform on the curve) and `CURV2D_ERR_TYPE_MISMATCH`
if the curve is not of the requested family.

```c
curv2d_status_t curv2d_circle_get_params (const curv2d_curve_t *, curv2d_circle_params_t *);
curv2d_status_t curv2d_ellipse_get_params(const curv2d_curve_t *, curv2d_ellipse_params_t *);
curv2d_status_t curv2d_hypotrochoid_get_params(const curv2d_curve_t *, curv2d_hypotrochoid_params_t *);
curv2d_status_t curv2d_epitrochoid_get_params (const curv2d_curve_t *, curv2d_epitrochoid_params_t *);
curv2d_status_t curv2d_spiral_archimedean_get_params(const curv2d_curve_t *, curv2d_spiral_archimedean_params_t *);
curv2d_status_t curv2d_spiral_logarithmic_get_params(const curv2d_curve_t *, curv2d_spiral_logarithmic_params_t *);
```

(A hypocycloid/epicycloid reports the trochoid family, so
`curv2d_hypotrochoid_get_params` / `curv2d_epitrochoid_get_params` read them back,
with `d == r`.)

### 6.4 Parametric domains (summary)

`t` is a pure real parameter; `curv2d_curve_evaluate` accepts **any** finite `t`
for every family (the "Evaluation domain" column). The "Suggested domain" is only
the convenience default reported in `curv2d_curve_info_t`; it is never enforced.
"Period" is the geometric period in `t` (the curve retraces identical points).

| Family | Evaluation domain | Period in `t` | Suggested domain | Closure (v1) |
| --- | --- | --- | --- | --- |
| Circle | all finite `t` ∈ ℝ | `2π` | `[0, 2π]` | `CLOSED` |
| Ellipse | all finite `t` ∈ ℝ | `2π` | `[0, 2π]` | `CLOSED` |
| Hypotrochoid | all finite `t` ∈ ℝ | `2π·q` iff `R/r = p/q` rational (lowest terms); otherwise none (quasi-periodic) | `[0, 2π]` | `UNKNOWN` |
| Epitrochoid | all finite `t` ∈ ℝ | `2π·q` iff `R/r = p/q` rational (lowest terms); otherwise none (quasi-periodic) | `[0, 2π]` | `UNKNOWN` |
| Spiral (Archimedean / logarithmic) | all finite `t` ∈ ℝ | none (not periodic) | `[theta_min, theta_max]` (from params) | `OPEN` |

Notes:

- For circle and ellipse the parameter `t` is the standard angle; the geometry is
  `2π`-periodic and closed over any interval of length `2π`.
- For the trochoids `t` is the rolling angle (the angle of the rolling circle's
  centre). The curve is geometrically periodic **only** when `R : r` is rational;
  when it is, one full, closed pattern is traced over `t ∈ [0, 2π·q]`
  (equivalently, for integer `R, r`, over `t ∈ [0, 2π · r / gcd(R, r)]`). When the
  ratio is irrational the curve never closes (it is quasi-periodic and fills a
  region). Because v1 does not classify `double` ratios (see §7), the suggested
  domain is a single rolling revolution `[0, 2π]` and the caller chooses how many
  windings to sample.
- For spirals `t` is the polar angle. A spiral is never periodic and never closes
  (closure `OPEN`); its suggested domain is exactly the `[theta_min, theta_max]`
  supplied at construction.

---

## 7. Evaluation vs closure vs sampling interval

These are three distinct concepts and the API keeps them separate.

1. **Mathematical evaluation** — `curv2d_curve_evaluate` is defined for *every*
   real `t`. There is no restriction to any interval.

2. **Closure (an analytic property).** A trochoid closes **iff** the ratio
   `R : r` is rational. If `R/r = p/q` in lowest integer terms, the curve closes
   after `q` revolutions of the base parameter, i.e. over `t ∈ [0, 2πq]`
   (equivalently, for integer `R, r`, the closing period is
   `2π · r / gcd(R, r)`). This is documented as a *mathematical condition*.

   **v1 does not attempt to detect this from `double` inputs.** A floating-point
   ratio cannot be reliably classified as rational (`5.0/3.0` vs a value that is
   "almost" `5/3`), and guessing would violate goal #8. Therefore trochoid
   `closure` is reported as `CURV2D_CLOSURE_UNKNOWN`, and `suggested_domain`
   defaults to a single base revolution `[0, 2π]` purely as a convenience.

   A future, *explicit* period/closure API that takes exact rational inputs
   (e.g. integer `R, r`) is reserved (§12.3).

3. **Sampling interval (the caller's choice).** The caller is always free to
   sample over any `[t_start, t_end]` it wants, independent of the suggested
   domain or closure. For trochoids, the caller who knows the intended ratio
   chooses the number of windings explicitly.

---

## 8. Sampling (`curv2d/curve.h`)

Sampling turns a curve into a sequence of `curv2d_point_t`. The sampler is
generic (it drives any curve through `curv2d_curve_evaluate` and never knows the
family) and supports both memory modes.

### 8.1 Sampling parameters

```c
typedef enum {
    CURV2D_SAMPLE_BY_COUNT = 0, /* Exactly `count` points over [t_start, t_end]. */
    CURV2D_SAMPLE_BY_STEP       /* Points at t_start + i*step, never exceeding t_end. */
    /* CURV2D_SAMPLE_ADAPTIVE reserved for a future milestone. */
} curv2d_sample_mode_t;

typedef struct {
    curv2d_sample_mode_t mode;
    double               t_start;
    double               t_end;
    size_t               count;  /* Used when mode == CURV2D_SAMPLE_BY_COUNT. */
    double               step;   /* Used when mode == CURV2D_SAMPLE_BY_STEP. */
} curv2d_sample_params_t;
```

### 8.2 Conventions (pinned down)

**BY_COUNT — includes both endpoints.**

- Requires `count >= 1`; `count == 0` → `CURV2D_ERR_INVALID_PARAM`.
- Requires `t_start`, `t_end` finite → otherwise `CURV2D_ERR_INVALID_PARAM`.
- For `count == 1`: a single point at `t_start`.
- For `count >= 2`: point `i` is at
  `t_i = t_start + i * (t_end - t_start) / (count - 1)` for `i = 0 … count-1`.
  The implementation sets `t_0 = t_start` and `t_{count-1} = t_end` **exactly**
  (not via the formula) so both endpoints are reproduced without floating-point
  drift. Interior parameters are computed with the per-pass hoisted stride
  `t_i = t_start + i * ((t_end - t_start) / (count - 1))`, which may differ from
  the naive one-shot formula by at most one ulp.
- Produces **exactly `count`** points. `t_end < t_start` is allowed (descending
  sampling); `t_end == t_start` yields `count` coincident points.
- Count never overflows (it *is* `count`), so BY_COUNT cannot return
  `CURV2D_ERR_OVERFLOW`.

**BY_STEP — fixed positive step, never exceeds the final bound.**

- Requires `step` finite and `> 0`, `t_start`/`t_end` finite, and
  `t_end >= t_start`; otherwise `CURV2D_ERR_INVALID_PARAM`.
- Let `span = t_end - t_start` (so `span >= 0`). The number of **intervals** is
  computed deterministically as:

  ```c
  double ratio = span / step;                 /* exact IEEE-754 division */
  double snapped = ratio;
  /* Snap to the nearest integer only when ratio is within a small relative
     tolerance of it, to absorb rounding when step divides span (near-)exactly.
     round() is used (not nearbyint) so the result never depends on the current
     FP rounding mode. */
  if (fabs(ratio - round(ratio))
          <= CURV2D_SAMPLE_EPS * fmax(1.0, fabs(ratio)))
      snapped = round(ratio);

  double n_as_double = floor(snapped) + 1.0;  /* number of points, as double */

  /* Overflow guard BEFORE any double -> size_t conversion. Converting a double
     that is >= 2^(size_t bits) to size_t is undefined behaviour in C, so the
     bound is checked on the double value first. */
  if (!(n_as_double <= CURV2D_SAMPLE_MAX_COUNT_D))   /* also rejects NaN */
      return CURV2D_ERR_OVERFLOW;

  size_t n        = (size_t) n_as_double;     /* now provably in range */
  size_t intervals = n - 1;                   /* number of intervals */
  ```

- Point `i` is at `t_i = t_start + i * step` for `i = 0 … n-1`, with the final
  point **clamped** so that `t_{n-1} = min(t_start + (n-1)*step, t_end)`. This
  makes the "never exceeds `t_end`" guarantee exact even under rounding.
- **Step does not divide the interval (the general case):** the leftover span
  `t_end - (t_start + intervals*step) ∈ (0, step)` is **not** sampled; `t_end`
  itself is **not** a sample point. Example: `t_start = 0`, `t_end = 1.0`,
  `step = 0.3` → `ratio = 3.333…` → `intervals = 3`, `n = 4`, samples at
  `{0.0, 0.3, 0.6, 0.9}`; `1.0` is not included (the final `0.1` tail is dropped).
- **Step divides the interval exactly:** `t_end` *is* the last sample. Example:
  `t_start = 0`, `t_end = 1.0`, `step = 0.25` → `ratio = 4.0` (snapped) →
  `intervals = 4`, `n = 5`, samples at `{0.0, 0.25, 0.5, 0.75, 1.0}`.
- `t_end == t_start` yields exactly one point at `t_start` (`span = 0`,
  `intervals = 0`, `n = 1`).

#### Numerical tolerance and extreme cases (BY_STEP)

- **Tolerance.** `CURV2D_SAMPLE_EPS = 1e-9` is a *relative* tolerance used solely
  to snap `ratio = span/step` to an integer when it is already within the
  floating-point rounding regime of one. It is an internal implementation
  constant (documented here, not a public macro). `snapped` is only ever nudged
  when `ratio` is within `1e-9 * max(1, |ratio|)` of an integer, so a genuinely
  non-dividing step (e.g. `ratio = 3.333…`) is never affected. Rationale: the
  common intent "this step divides the range" must reliably include `t_end`
  despite the fact that values like `1.0/0.1` are not exactly `10` in binary
  floating point.
- **Conversion safety (`double` → `size_t`).** The point count is validated as a
  `double` *before* any cast. `CURV2D_SAMPLE_MAX_COUNT_D` is the largest count
  representable both as a `size_t` and exactly as a `double`; concretely it is
  `min(SIZE_MAX, 2^53)` rounded down to an integer the implementation can compare
  safely. Any `n_as_double` above it (or NaN) yields `CURV2D_ERR_OVERFLOW`. This
  avoids the undefined behaviour of casting an out-of-range `double` to `size_t`
  and the silent truncation that would produce an undersized buffer count.
- **Byte-size overflow.** For the allocating path (§8.5), the required byte size
  `n * sizeof(curv2d_point_t)` is itself checked for `size_t` overflow before
  allocation; failure yields `CURV2D_ERR_OVERFLOW`.
- **Extreme inputs already excluded upstream:** non-finite `t_start`, `t_end` or
  `step`, `step <= 0`, and `t_end < t_start` are rejected with
  `CURV2D_ERR_INVALID_PARAM` before any of the above arithmetic runs, so `span`
  is a finite value `>= 0` and `ratio` is a finite value `>= 0`.

A caller that needs `t_end` guaranteed should use BY_COUNT (or pick a `step` that
divides the range). Both modes validate every `double` with `isfinite()`.

### 8.3 Predictable buffer sizing

The point count is fully determined by the sample params **without a curve**, so
callers can size their own buffers deterministically:

```c
/* Writes to *out_count the number of points a sample with these params would
   produce. Returns CURV2D_ERR_NULL_POINTER (params/out_count NULL),
   CURV2D_ERR_INVALID_PARAM (invalid params), or CURV2D_ERR_OVERFLOW.
   Does not touch any curve. */
curv2d_status_t curv2d_sample_count(const curv2d_sample_params_t *params,
                                    size_t                       *out_count);
```

**Consistency guarantee (identical conventions).** `curv2d_sample_count`,
`curv2d_curve_sample` and `curv2d_curve_sample_alloc` compute the point count
through the *same* internal helper and the *same* validation. Therefore, for any
given `params`:

- they return the *same* status for validation/overflow errors;
- when they succeed, the count from `curv2d_sample_count` is **exactly** the
  number of points the samplers produce — never off by one, never a rounding
  disagreement at the endpoint;
- a buffer sized from `curv2d_sample_count` is therefore always exactly large
  enough for a subsequent `curv2d_curve_sample` with the same `params`.

Resulting formulas:

- BY_COUNT → `*out_count == params->count`.
- BY_STEP  → `*out_count == intervals + 1` using the snapping rule of §8.2.

### 8.4 Mode A — caller-provided buffer (no internal allocation)

The animation-friendly path: the caller owns the memory and may reuse it across
frames. The library never allocates here.

```c
/* Samples `curve` into the caller's buffer.
   Parameters:
     out_points : caller-owned array of at least `capacity` curv2d_point_t.
                  May be NULL ONLY when capacity == 0 (pure sizing query).
     capacity   : the buffer's size measured in POINTS (not bytes).
     out_count  : receives the number of points WRITTEN (see per-status rules).
   Returns:
     CURV2D_OK                  : all `required` points were written;
                                  *out_count == required (<= capacity).
     CURV2D_ERR_NULL_POINTER    : curve, params or out_count is NULL; or
                                  out_points is NULL while capacity != 0.
     CURV2D_ERR_INVALID_PARAM   : invalid sample params (see §8.2).
     CURV2D_ERR_OVERFLOW        : the required count overflows size_t.
     CURV2D_ERR_BUFFER_TOO_SMALL: capacity < required count. *out_count is set to
                                  the required count so the caller can grow and
                                  retry; out_points is NOT modified. (This is also
                                  how a capacity == 0 sizing query reports the
                                  needed size.)
     CURV2D_ERR_NON_FINITE      : a computed coordinate was NaN/Inf. A PARTIAL
                                  result is kept: *out_count holds the number of
                                  leading finite points actually written
                                  (out_points[0 .. *out_count-1] are valid); the
                                  offending point and any after it are not
                                  written. */
curv2d_status_t curv2d_curve_sample(const curv2d_curve_t         *curve,
                                    const curv2d_sample_params_t *params,
                                    curv2d_point_t               *out_points,
                                    size_t                        capacity,
                                    size_t                       *out_count);
```

**Sizing query (`capacity == 0`).** Passing `capacity == 0` is an explicit,
supported request for the required size, and in that case **`out_points` may be
NULL**. The function computes and validates `required` and returns
`CURV2D_ERR_BUFFER_TOO_SMALL` with `*out_count == required` (the conventions in
§8.2 always yield `required >= 1`, so a zero-capacity call is never "big
enough"). `out_points == NULL` combined with `capacity != 0` remains an error
(`CURV2D_ERR_NULL_POINTER`).

**Memory-safety guarantee.** `curv2d_curve_sample` never writes past index
`capacity - 1`. The capacity check happens first: when `capacity < required` it
writes nothing to `out_points` and returns `CURV2D_ERR_BUFFER_TOO_SMALL`.
`required` is computed with the same overflow-checked helper as
`curv2d_sample_count`, so it is always a valid, non-wrapped `size_t`. When
`capacity >= required`, the sampler fills `out_points` in a single pass; it writes
at most `required` points and sets `*out_count` to the number actually written
(`required` on `CURV2D_OK`, or the finite prefix length on
`CURV2D_ERR_NON_FINITE`).

**Partial-result rationale.** Allowing a documented partial result on
`CURV2D_ERR_NON_FINITE` keeps this the single-pass, allocation-free hot path: the
sampler writes each point as it is computed and stops at the first non-finite
coordinate, rather than performing a separate validating pass just to preserve an
all-or-nothing guarantee. Callers that treat any non-finite result as fatal can
simply ignore the partial data; callers that want the valid prefix (e.g. to draw
up to the discontinuity) have it in `out_points[0 .. *out_count-1]`.

Ownership: the caller owns `out_points` entirely; the library only writes into
it. Nothing to free on the library's behalf.

### 8.5 Mode B — library-managed allocation (convenience)

```c
typedef struct {
    curv2d_point_t *points; /* Library-owned until freed. */
    size_t          count;  /* Number of valid points. */
} curv2d_point_buffer_t;

/* Allocates exactly the needed buffer (required count * sizeof(curv2d_point_t),
   itself overflow-checked) and samples into it.
   On success returns CURV2D_OK and *out_buffer owns heap memory; release it with
   curv2d_point_buffer_free. On any failure returns the error and zeroes
   *out_buffer (points = NULL, count = 0). Possible errors:
     CURV2D_ERR_NULL_POINTER  (curve, params or out_buffer is NULL),
     CURV2D_ERR_INVALID_PARAM (invalid sample params),
     CURV2D_ERR_OVERFLOW      (count or byte size overflows size_t),
     CURV2D_ERR_ALLOC         (allocation failed),
     CURV2D_ERR_NON_FINITE    (a computed coordinate was NaN/Inf; the buffer is
                               freed and *out_buffer zeroed). */
curv2d_status_t curv2d_curve_sample_alloc(const curv2d_curve_t         *curve,
                                          const curv2d_sample_params_t *params,
                                          curv2d_point_buffer_t        *out_buffer);

/* Frees a buffer from curv2d_curve_sample_alloc and zeroes the struct.
   Passing NULL, or a zeroed/already-freed buffer, is a safe no-op. */
void curv2d_point_buffer_free(curv2d_point_buffer_t *buffer);
```

**All-or-nothing on non-finite (contrast with §8.4).** Unlike the caller-buffer
path, the allocating convenience path is all-or-nothing: on
`CURV2D_ERR_NON_FINITE` it frees the buffer it allocated and zeroes `*out_buffer`,
so the caller never owns a partially filled allocation and has nothing to free on
error. Callers that want the valid prefix of a curve with a non-finite point
should use `curv2d_curve_sample` with their own buffer (§8.4).

**Ownership rule:** memory returned via `curv2d_point_buffer_t.points` is
released by exactly one `curv2d_point_buffer_free`. Never `free()` it directly.

### 8.6 Typical usage

Reusable buffer (animation loop):

```c
curv2d_hypotrochoid_params_t hp = { .R = 5.0, .r = 3.0, .d = 2.0 };
curv2d_curve_t *curve = NULL;
curv2d_status_t st = curv2d_hypotrochoid_create(&hp, &curve);
if (st != CURV2D_OK) { /* handle st; curve is NULL */ }

/* Caller decides the windings explicitly (closure is UNKNOWN, by design). */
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
    st = curv2d_curve_sample(curve, &p, buf, needed, &n);
    /* ... hand buf/n to the renderer ... */
}

free(buf);
curv2d_curve_destroy(curve);
```

Library-managed (one-shot):

```c
curv2d_point_buffer_t out;
if (curv2d_curve_sample_alloc(curve, &p, &out) == CURV2D_OK) {
    /* use out.points[0 .. out.count-1] */
    curv2d_point_buffer_free(&out);
}
```

---

## 9. Threading and reentrancy

- The library holds **no global mutable state**.
- A `curv2d_curve_t` is **immutable** after creation. Multiple threads may call
  `curv2d_curve_evaluate` / `curv2d_curve_sample` on the *same* curve
  concurrently, provided **each thread uses its own output buffer**.
- `curv2d_curve_destroy` must not race with concurrent use of that curve.
- `curv2d_curve_sample_alloc` is reentrant (allocation per call); thread safety
  then depends only on the allocator.

---

## 10. Numerical robustness policy

- **Input validation at the boundary.** Every public entry point checks pointer
  arguments for `NULL` and every geometry-bound `double` with `isfinite()`.
- **No division by zero by construction.** Trochoid constructors reject `r == 0`
  (`CURV2D_ERR_DOMAIN`); the `(R∓r)/r` ratio is therefore always defined.
- **Degenerate curves rejected.** Non-positive radii/axes → `CURV2D_ERR_DOMAIN`.
- **Non-finite results surfaced, never hidden.** If evaluation yields NaN/Inf,
  the function returns `CURV2D_ERR_NON_FINITE` instead of writing garbage.
- **Periodic stability.** The implementation may reduce angles into a canonical
  range before `sin`/`cos` where it improves accuracy; this is internal and must
  not change documented results beyond floating-point tolerance.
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
- **No `errno`-style state.** Status is always returned.

---

## 11. Memory ownership — quick reference

| Function | Allocates? | Who frees | Release function |
| --- | --- | --- | --- |
| `curv2d_<family>_create` | Yes (one curve handle) | Caller | `curv2d_curve_destroy` |
| `curv2d_curve_destroy` | — | — | (is the release; NULL-safe) |
| `curv2d_curve_evaluate` | No | — | — |
| `curv2d_curve_sample` | No (caller buffer) | Caller owns buffer | — |
| `curv2d_curve_sample_alloc` | Yes (point buffer) | Caller | `curv2d_point_buffer_free` |
| `curv2d_point_buffer_free` | — | — | (is the release; NULL-safe) |
| `curv2d_status_string` / `curv2d_version_string` | No (static) | — | must **not** be freed |

---

## 12. Extensions

The opaque handle plus generic interface means each of these can be added
**without breaking the public API** (new headers/constructors, appended enum
values, new functions). Affine transforms (§12.1) are implemented; bounding boxes
and the rest remain reserved.

### 12.1 Affine transformations (implemented, `curv2d/transform.h`)

A 2D affine transform:

```c
typedef struct {
    double m00, m01, m02;  /* x' = m00*x + m01*y + m02 */
    double m10, m11, m12;  /* y' = m10*x + m11*y + m12 */
} curv2d_affine_t;
```

Because curves are immutable, transforms use a **decorator constructor** that
copies the base curve and returns a *new*, independent immutable curve applying
the transform after evaluation (the base may be destroyed separately):

```c
curv2d_status_t curv2d_curve_transformed_create(const curv2d_curve_t  *base,
                                                const curv2d_affine_t *transform,
                                                curv2d_curve_t       **out_curve);
```

with pure value builders `curv2d_affine_identity`, `curv2d_affine_translation`,
`curv2d_affine_rotation`, `curv2d_affine_scaling`, and `curv2d_affine_multiply`
(composition: `multiply(a, b)` applies `b` first, then `a`).

**Composition semantics (resolves §14 open question).** Wrapping a curve that
already carries a transform composes the new transform *on the outside*: the
effective transform of `transformed_create(base, T)` is `T * base_transform`, so
it is applied after any transform already on `base`. The transformed curve keeps
the base's family, name, closure and suggested domain; only the sampled/evaluated
points are transformed.

### 12.2 Bounding boxes — exact vs estimated (implemented, `curv2d/bounds.h`)

```c
typedef struct {
    curv2d_point_t min;
    curv2d_point_t max;
} curv2d_bounds_t;
```

The two kinds of bound are **separate, clearly named** functions so callers
always know which they are getting (goal #8). Bounds are reported in output
space, i.e. after any affine transform on the curve has been applied.

```c
/* Exact analytic AABB. Returns CURV2D_ERR_UNSUPPORTED for families without a
   closed-form AABB. */
curv2d_status_t curv2d_curve_bounds_exact(const curv2d_curve_t *curve,
                                          curv2d_bounds_t      *out_bounds);

/* Numerical estimate obtained by sampling (same conventions as
   curv2d_curve_sample). Accuracy grows with the sample count. */
curv2d_status_t curv2d_curve_bounds_sampled(const curv2d_curve_t         *curve,
                                            const curv2d_sample_params_t *params,
                                            curv2d_bounds_t              *out_bounds);
```

`_bounds_exact` is dispatched through a per-family function pointer (NULL ⇒
`UNSUPPORTED`), keeping the core family-agnostic. Implemented, **transform-aware**,
exact results:

- **Circle:** with affine `m`, centre maps to `X0 = m00·cx + m01·cy + m02`,
  `Y0 = m10·cx + m11·cy + m12`; half-extents `r·√(m00²+m01²)` and `r·√(m10²+m11²)`.
  (Identity transform reduces to `[cx±r] × [cy±r]`.)
- **Ellipse:** same `X0`, `Y0`; half-extents `√((m00·a)²+(m01·b)²)` and
  `√((m10·a)²+(m11·b)²)`.
- **Trochoids / spirals:** no closed-form AABB → `UNSUPPORTED`; use
  `_bounds_sampled`. (A trochoid still lies within an exact bounding *circle* of
  radius `|R∓r| + d`, but that is not an axis-aligned box.)

`_bounds_sampled` is generic: it drives the same internal count/parameter/eval
helpers as the sampler (so the transform is applied) and returns
`CURV2D_ERR_NON_FINITE` if any sampled point is non-finite.

### 12.3 Period / closure detection for integer ratios (implemented)

The library does not infer rationality from a curve's `double` `R/r` (§7), but a
caller that knows the exact integer ratio can obtain the closing domain through
this explicit helper, which lives in `curv2d/trochoid.h`:

```c
/* Closes over t in [0, 2*pi * q], q = r_int / gcd(R_int, r_int); out_closure is
   CURV2D_CLOSURE_CLOSED. Either out pointer may be NULL (but not both). */
curv2d_status_t curv2d_trochoid_period_rational(long R_int, long r_int,
                                                curv2d_interval_t *out_domain,
                                                curv2d_closure_t  *out_closure);
```

### 12.4 New curve families

New families (additional spirals, Lissajous, roses, …) slot in as new headers +
constructors + an appended `curv2d_curve_type_t` value. No existing public
symbol changes.

---

## 13. WebAssembly binding (implemented)

The core stays free of any Emscripten/browser dependency. The binding
(`bindings/wasm/`, built only under Emscripten) is a thin shim over the public C
API whose only job is to minimise JS ↔ WASM crossings:

- `curv2d_point_t` is layout-compatible with `Float64Array` pairs, so a sampled
  buffer is read directly out of WASM linear memory with no per-point marshalling.
- The shim (`curv2d_wasm.c`) returns handles directly, and samples into a buffer
  (either caller-provided via `curv2d_wasm_sample_into`, the allocation-free
  animation path, or library-allocated via `curv2d_wasm_sample_alloc`).
- A small ES-module wrapper (`curv2d.mjs`, `loadCurv2d` + a `Curve` class) gives
  JavaScript an ergonomic API; a Node smoke test runs in CI.
- For animation loops that resample every frame, the wrapper also offers a
  reusable `Sampler` (`curv2d.createSampler()`): a persistent WASM-side point
  buffer that grows only when a larger capacity is needed and returns
  zero-copy `Float64Array` views — no per-call allocation, free or copy. The
  one-shot `Curve#sampleBy*` methods keep their owned-copy contract but now
  delegate to a shared internal sampler (a single reused buffer instead of a
  malloc/copy/free per call).

The build emits an ES6 module (`curv2d_wasm.mjs` + `.wasm`) via
`-sMODULARIZE -sEXPORT_ES6`. No WASM concern leaks into `include/curv2d/`.

---

## 14. Open questions to resolve before 1.0

1. **Custom allocator hook.** Should `curv2d_curve_sample_alloc` and constructors
   accept an optional `{malloc, free}` pair for arena embedding? Deferred; the
   dual-mode sampling already covers the hot path.
2. **Adaptive sampling** (`CURV2D_SAMPLE_ADAPTIVE`): error-metric definition and
   output-count determinism (which interacts with predictable buffer sizing).
3. **Per-family parameter read-back** (§6.3): include in 1.0 or keep optional?

*(Resolved: transform composition semantics — see §12.1.)*

---

## 15. Implementation milestones

This design supports an incremental build.

**Milestone 1 (implemented):**

1. `types.h` — point, interval, status (+ `curv2d_status_string`), type tag,
   closure enum.
2. `curve.h` — opaque handle; `evaluate`; `get_info` / `type` /
   `suggested_domain`; `destroy`; both sampling functions + `curv2d_sample_count`.
3. `circle.h` + `ellipse.h` — public params structs and validated constructors
   (`closure = CLOSED`, `suggested_domain = [0, 2π]`).
4. CTest-based unit tests: mathematical correctness, invariants, boundary
   conditions, invalid parameters, degenerate cases, sampling consistency
   (including BY_COUNT/BY_STEP conventions and `curv2d_sample_count` agreement),
   and memory management.

**Milestone 2 (implemented):**

5. `trochoid.h` — hypotrochoid and epitrochoid params + validated constructors
   (`closure = UNKNOWN`, `suggested_domain = [0, 2π]`), reusing the generic
   interface unchanged.
6. Unit tests: reference points, the degenerate `d = 0` circle, the `R = 2r`
   ellipse identity, the distance envelope, parameter validation (including the
   `r > 0` division-by-zero guard), and non-finite surfacing for very large `t`
   (exercising the partial-result sampling path).

**Milestone 3 (implemented):**

7. `spiral.h` — Archimedean and logarithmic spiral params + validated
   constructors (`closure = OPEN`, `suggested_domain = [theta_min, theta_max]`),
   again on the generic interface unchanged.
8. Unit tests: reference points, the linear/exponential radius laws, Archimedean
   equal-turn spacing, logarithmic self-similarity, parameter validation
   (`b != 0`, `a > 0` for logarithmic, domain ordering), and overflow-to-non-finite
   for large angles.

**Milestone 4 (implemented):**

9. WebAssembly binding (`bindings/wasm/`): the C shim, the ES-module wrapper, a
   Node smoke test (run in CI) and a canvas demo. See §13. No changes to the core
   public API.

**Milestone 5 (implemented):**

10. `transform.h` — affine transforms and the immutable transformed-curve
    decorator (§12.1), applied centrally in evaluation/sampling. Also exposed in
    the WASM binding. Unit tests cover the builders, translation/rotation/scaling,
    composition order, base-independent lifetime, and validation.

**Milestone 6 (implemented):**

11. `bounds.h` — exact (transform-aware, per-family dispatch) and sampled
    (generic) bounding boxes (§12.2), also exposed in the WASM binding. Unit tests
    cover circle/ellipse exact bounds, exact-vs-sampled agreement (including a
    scaled+rotated circle), the `UNSUPPORTED` path for trochoids, and validation.

**Milestone 7 (implemented) — feature-complete vs the specification:**

12. Cycloids (`curv2d_hypocycloid_create` / `curv2d_epicycloid_create`, the
    trochoid `d == r` case) — completing the spec's curve list; per-family
    `_get_params` accessors (§6.3); and `curv2d_trochoid_period_rational` for
    integer ratios (§12.3). Cycloids and the period helper are also in the WASM
    binding. Unit tests cover all three.

The only remaining *optional* feature is adaptive sampling
(`CURV2D_SAMPLE_ADAPTIVE`), which the specification lists as future work.

---

## 16. Appendix — consolidated public API

This appendix is the authoritative, copy-ready summary of the public surface.
Symbols are tagged **[M1]** (milestone 1: core, circle, ellipse, sampling),
**[M2]** (trochoids), **[M3]** (spirals), **[M5]** (affine transforms), **[M6]**
(bounding boxes), **[M7]** (cycloids, parameter accessors, rational period) —
milestone 4 was the WASM binding, which adds no core symbols
— or **[reserved]** (declared/named now for consistency, implemented later).
Reserved symbols are *not* shipped yet and may be refined before they land.

### 16.1 `curv2d/types.h`  [M1]

```c
typedef struct { double x; double y; } curv2d_point_t;
typedef struct { double t_min; double t_max; } curv2d_interval_t;

typedef enum {
    CURV2D_OK = 0,
    CURV2D_ERR_NULL_POINTER,
    CURV2D_ERR_INVALID_PARAM,
    CURV2D_ERR_DOMAIN,
    CURV2D_ERR_BUFFER_TOO_SMALL,
    CURV2D_ERR_NON_FINITE,
    CURV2D_ERR_OVERFLOW,
    CURV2D_ERR_ALLOC,
    CURV2D_ERR_TYPE_MISMATCH,
    CURV2D_ERR_UNSUPPORTED
} curv2d_status_t;

typedef enum {
    CURV2D_CURVE_CIRCLE = 0,
    CURV2D_CURVE_ELLIPSE,
    CURV2D_CURVE_HYPOTROCHOID,
    CURV2D_CURVE_EPITROCHOID,
    CURV2D_CURVE_SPIRAL
} curv2d_curve_type_t;

typedef enum {
    CURV2D_CLOSURE_UNKNOWN = 0,
    CURV2D_CLOSURE_OPEN,
    CURV2D_CLOSURE_CLOSED
} curv2d_closure_t;

const char *curv2d_status_string(curv2d_status_t status);  /* [M1] */
```

### 16.2 `curv2d/curv2d.h`  [M1]

```c
#define CURV2D_VERSION_MAJOR 0
#define CURV2D_VERSION_MINOR 1
#define CURV2D_VERSION_PATCH 0
#define CURV2D_VERSION (CURV2D_VERSION_MAJOR*10000 + CURV2D_VERSION_MINOR*100 + CURV2D_VERSION_PATCH)

const char *curv2d_version_string(void);
/* Umbrella header: includes ONLY the headers actually shipped. Currently:
   types.h, curve.h, circle.h, ellipse.h, trochoid.h, spiral.h, transform.h,
   bounds.h. */
```

### 16.3 `curv2d/curve.h`

```c
typedef struct curv2d_curve curv2d_curve_t;   /* opaque */  /* [M1] */

typedef struct {
    curv2d_curve_type_t type;
    const char         *name;
    curv2d_interval_t   suggested_domain;
    curv2d_closure_t    closure;
} curv2d_curve_info_t;                                         /* [M1] */

/* Introspection */
curv2d_status_t     curv2d_curve_get_info(const curv2d_curve_t *curve,
                                          curv2d_curve_info_t *out_info);   /* [M1] */
curv2d_curve_type_t curv2d_curve_type(const curv2d_curve_t *curve);        /* [M1] */
curv2d_status_t     curv2d_curve_suggested_domain(const curv2d_curve_t *curve,
                                                  curv2d_interval_t *out_domain); /* [M1] */

/* Evaluation */
curv2d_status_t curv2d_curve_evaluate(const curv2d_curve_t *curve,
                                      double t,
                                      curv2d_point_t *out_point);           /* [M1] */

/* Destruction (NULL-safe) */
void curv2d_curve_destroy(curv2d_curve_t *curve);                          /* [M1] */

/* Sampling */
typedef enum {
    CURV2D_SAMPLE_BY_COUNT = 0,
    CURV2D_SAMPLE_BY_STEP
    /* CURV2D_SAMPLE_ADAPTIVE reserved */
} curv2d_sample_mode_t;                                                    /* [M1] */

typedef struct {
    curv2d_sample_mode_t mode;
    double               t_start;
    double               t_end;
    size_t               count;   /* BY_COUNT */
    double               step;    /* BY_STEP  */
} curv2d_sample_params_t;                                                  /* [M1] */

typedef struct {
    curv2d_point_t *points;
    size_t          count;
} curv2d_point_buffer_t;                                                   /* [M1] */

curv2d_status_t curv2d_sample_count(const curv2d_sample_params_t *params,
                                    size_t *out_count);                   /* [M1] */

curv2d_status_t curv2d_curve_sample(const curv2d_curve_t *curve,
                                    const curv2d_sample_params_t *params,
                                    curv2d_point_t *out_points,
                                    size_t capacity,
                                    size_t *out_count);                   /* [M1] */

curv2d_status_t curv2d_curve_sample_alloc(const curv2d_curve_t *curve,
                                          const curv2d_sample_params_t *params,
                                          curv2d_point_buffer_t *out_buffer); /* [M1] */

void curv2d_point_buffer_free(curv2d_point_buffer_t *buffer);             /* [M1] */
```

### 16.4 `curv2d/circle.h`  [M1]

```c
typedef struct { double cx, cy; double r; } curv2d_circle_params_t;

curv2d_status_t curv2d_circle_create(const curv2d_circle_params_t *params,
                                     curv2d_curve_t **out_curve);
curv2d_status_t curv2d_circle_get_params(const curv2d_curve_t *curve,
                                         curv2d_circle_params_t *out_params); /* [M7] */
```

### 16.5 `curv2d/ellipse.h`  [M1]

```c
typedef struct { double cx, cy; double a, b; } curv2d_ellipse_params_t;

curv2d_status_t curv2d_ellipse_create(const curv2d_ellipse_params_t *params,
                                      curv2d_curve_t **out_curve);
curv2d_status_t curv2d_ellipse_get_params(const curv2d_curve_t *curve,
                                          curv2d_ellipse_params_t *out_params); /* [M7] */
```

### 16.6 `curv2d/trochoid.h`  [M2; cycloids / accessors / period M7]

```c
typedef struct { double R, r, d; } curv2d_hypotrochoid_params_t;
typedef struct { double R, r, d; } curv2d_epitrochoid_params_t;
typedef struct { double R, r; }    curv2d_hypocycloid_params_t;  /* [M7] */
typedef struct { double R, r; }    curv2d_epicycloid_params_t;   /* [M7] */

curv2d_status_t curv2d_hypotrochoid_create(const curv2d_hypotrochoid_params_t *params,
                                           curv2d_curve_t **out_curve);
curv2d_status_t curv2d_epitrochoid_create (const curv2d_epitrochoid_params_t *params,
                                           curv2d_curve_t **out_curve);

/* Cycloids (d == r):                                                      [M7] */
curv2d_status_t curv2d_hypocycloid_create(const curv2d_hypocycloid_params_t *params,
                                          curv2d_curve_t **out_curve);
curv2d_status_t curv2d_epicycloid_create (const curv2d_epicycloid_params_t *params,
                                          curv2d_curve_t **out_curve);

/* Parameter read-back and integer-ratio period:                          [M7] */
curv2d_status_t curv2d_hypotrochoid_get_params(const curv2d_curve_t *, curv2d_hypotrochoid_params_t *);
curv2d_status_t curv2d_epitrochoid_get_params (const curv2d_curve_t *, curv2d_epitrochoid_params_t *);
curv2d_status_t curv2d_trochoid_period_rational(long R_int, long r_int,
                                                curv2d_interval_t *out_domain,
                                                curv2d_closure_t  *out_closure);
```

### 16.7 `curv2d/spiral.h`  [M3 — implemented]

```c
typedef struct { double cx, cy; double a, b; double theta_min, theta_max; }
    curv2d_spiral_archimedean_params_t;
typedef struct { double cx, cy; double a, b; double theta_min, theta_max; }
    curv2d_spiral_logarithmic_params_t;

curv2d_status_t curv2d_spiral_archimedean_create(
    const curv2d_spiral_archimedean_params_t *params, curv2d_curve_t **out_curve);
curv2d_status_t curv2d_spiral_logarithmic_create(
    const curv2d_spiral_logarithmic_params_t *params, curv2d_curve_t **out_curve);
curv2d_status_t curv2d_spiral_archimedean_get_params(
    const curv2d_curve_t *, curv2d_spiral_archimedean_params_t *); /* [M7] */
curv2d_status_t curv2d_spiral_logarithmic_get_params(
    const curv2d_curve_t *, curv2d_spiral_logarithmic_params_t *); /* [M7] */
```

### 16.8 `curv2d/transform.h`  [M5 — implemented]

```c
typedef struct { double m00, m01, m02; double m10, m11, m12; } curv2d_affine_t;

curv2d_affine_t curv2d_affine_identity(void);
curv2d_affine_t curv2d_affine_translation(double tx, double ty);
curv2d_affine_t curv2d_affine_rotation(double radians);
curv2d_affine_t curv2d_affine_scaling(double sx, double sy);
curv2d_affine_t curv2d_affine_multiply(curv2d_affine_t a, curv2d_affine_t b);

curv2d_status_t curv2d_curve_transformed_create(const curv2d_curve_t  *base,
                                                const curv2d_affine_t *transform,
                                                curv2d_curve_t       **out_curve);
```

### 16.9 `curv2d/bounds.h`  [M6 — implemented]

```c
typedef struct { curv2d_point_t min; curv2d_point_t max; } curv2d_bounds_t;

curv2d_status_t curv2d_curve_bounds_exact(const curv2d_curve_t *curve,
                                          curv2d_bounds_t      *out_bounds);
curv2d_status_t curv2d_curve_bounds_sampled(const curv2d_curve_t         *curve,
                                            const curv2d_sample_params_t *params,
                                            curv2d_bounds_t              *out_bounds);
```

### 16.10 Reserved (summary)

- `CURV2D_SAMPLE_ADAPTIVE` sampling mode — the one remaining *optional* feature
  (needs an error-metric / output-determinism design; §14).
- Custom allocator hook for `_sample_alloc` / constructors (§14).
- Additional curve families (Lissajous, roses, …; §12.4).

These introduce no changes to the shipped symbols above; they only append new
enum values, headers and functions.
