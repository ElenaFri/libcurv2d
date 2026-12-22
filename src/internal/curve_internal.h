/*
 * libcurv2d - internal/curve_internal.h
 *
 * Private definitions shared across the implementation. This header is NEVER
 * installed and is not part of the public API.
 */
#ifndef CURV2D_INTERNAL_CURVE_INTERNAL_H
#define CURV2D_INTERNAL_CURVE_INTERNAL_H

#include <curv2d/types.h>
#include <curv2d/curve.h>
#include <curv2d/circle.h>
#include <curv2d/ellipse.h>
#include <curv2d/trochoid.h>
#include <curv2d/spiral.h>
#include <curv2d/transform.h>
#include <curv2d/bounds.h>

/* High-precision pi; M_PI is not part of ISO C, so we define our own. */
#define CURV2D_PI     3.14159265358979323846264338327950288
#define CURV2D_TWO_PI (2.0 * CURV2D_PI)

/* Per-family evaluation function. It performs the raw geometric computation
 * only; finiteness is validated by the generic curv2d_curve_evaluate /
 * samplers, not here. */
typedef void (*curv2d_eval_fn)(const curv2d_curve_t *curve,
                               double                t,
                               curv2d_point_t       *out_point);

/* Optional fast batch path for uniform parameter grids: fills
 * out_points[i] with the RAW (pre-transform) point at t_start + i*stride,
 * i in [0, count). NULL when the family has none (spirals): the generic
 * per-point loop is used instead. */
typedef void (*curv2d_batch_fn)(const curv2d_curve_t *curve,
                                double t_start, double stride, size_t count,
                                curv2d_point_t *out_points);

/* Per-family exact bounding-box function (NULL when the family has no
 * closed-form AABB). It must account for curve->transform. */
typedef curv2d_status_t (*curv2d_bounds_exact_fn)(const curv2d_curve_t *curve,
                                                  curv2d_bounds_t      *out_bounds);

/* Trig-kernel coefficients, precomputed at construction for the four "trig
 * families" (circle, ellipse, hypotrochoid, epitrochoid). The raw point is
 *   x = x0 + ax1*cos(t) + ax2*sin(t) + ax3*cos(k t) + ax4*sin(k t)
 *   y = y0 + ay1*cos(t) + ay2*sin(t) + ay3*cos(k t) + ay4*sin(k t)
 * Single-angle families (circle, ellipse) zero the k block and clear has_k.
 * Zeroed for spirals. */
typedef struct {
    double x0, y0;
    double ax1, ax2, ax3, ax4;
    double ay1, ay2, ay3, ay4;
    double k;
    int    has_k;
} curv2d_trig_coeffs_t;

/* Fast batch sampling is used only when every parameter of the grid stays
 * within this magnitude: beyond it the double grid itself wobbles by
 * ulp(t) >= ~9e-13 per step, and the smooth recurrence could deviate from
 * direct evaluation by more than the documented ~1e-12 sampling tolerance.
 * (Suggested domains keep |t| in [0, ~2*pi*100].) */
#define CURV2D_TRIG_FAST_T_MAX 4096.0

/* The concrete (opaque to callers) curve object.
 *
 * A curve is immutable after creation, which makes concurrent evaluation /
 * sampling with separate output buffers safe. The layout groups the
 * pointer- and double-aligned blocks so there are no padding holes; the handle
 * is opaque, so this layout is purely internal. */
struct curv2d_curve {
    curv2d_eval_fn         eval;
    curv2d_bounds_exact_fn bounds_exact; /* NULL if no closed-form AABB */
    curv2d_batch_fn        batch;       /* NULL if no uniform-grid fast path */
    const char            *name;         /* Static string. */
    curv2d_affine_t        transform;  /* applied after eval; identity by default */
    curv2d_interval_t      suggested_domain;
    curv2d_trig_coeffs_t   trig;       /* zero for the spiral families */
    union {
        curv2d_circle_params_t             circle;
        curv2d_ellipse_params_t             ellipse;
        curv2d_hypotrochoid_params_t       hypotrochoid;
        curv2d_epitrochoid_params_t        epitrochoid;
        curv2d_spiral_archimedean_params_t spiral_archimedean;
        curv2d_spiral_logarithmic_params_t spiral_logarithmic;
    } params;
    int                    has_transform; /* nonzero when transform is not identity */
    curv2d_curve_type_t    type;
    curv2d_closure_t       closure;
};

/* Allocates and zero-initialises a curve object (identity transform), or returns
 * NULL on failure. Defined in src/core/curve.c. */
curv2d_curve_t *curv2d_internal_curve_alloc(void);

/* Test-only fault injection, defined in src/core/curve.c and never installed:
 * makes the *next* curv2d_internal_curve_alloc() call fail (return NULL), then
 * auto-resets. Used solely by the unit tests to exercise CURV2D_ERR_ALLOC. */
void curv2d_internal_inject_alloc_failure(void);

/* Internal sampling helpers shared by the sampler and the bounding-box code.
 * All defined in src/core/curve.c. */
curv2d_status_t curv2d_internal_compute_count(const curv2d_sample_params_t *params,
                                              size_t                       *out_count);

/* BY_COUNT stride between consecutive interior parameters,
 * (t_end - t_start) / (count - 1); 0.0 for BY_STEP or count < 2. Hoisted once
 * per sampling pass so the per-point parameter costs one multiply instead of
 * a divide. */
double curv2d_internal_count_stride(const curv2d_sample_params_t *params,
                                    size_t                       count);

/* Parameter for sample index i (0 <= i < count). `stride` must come from
 * curv2d_internal_count_stride(params, count). Endpoints are pinned exactly;
 * interior BY_COUNT parameters are t_start + i*stride, within one ulp of the
 * naive i*(t_end - t_start)/(count - 1). */
double curv2d_internal_param_at(const curv2d_sample_params_t *params,
                                size_t count, size_t i, double stride);
void curv2d_internal_eval(const curv2d_curve_t *curve,
                          double t, curv2d_point_t *out_point);

/* Applies the curve's affine transform to a point in place (no-op when the
 * transform is exactly the identity). */
void curv2d_internal_transform(const curv2d_curve_t *curve,
                               curv2d_point_t *out_point);

/* Shared trig kernel (src/core/trig.c): assigned to curve->eval by the four
 * trig families, whose constructors fill curve->trig via the init helpers. */
void curv2d_trig_eval(const curv2d_curve_t *curve,
                       double t, curv2d_point_t *out_point);

/* Fast batch variant of the kernel over a uniform grid: angle-addition
 * recurrence, re-anchored with exact libm calls every
 * CURV2D_TRIG_ANCHOR_EVERY points, bounding the deviation from direct
 * evaluation to a few 1e-14 (see docs/API_DESIGN.md section 10). */
void curv2d_trig_batch(const curv2d_curve_t *curve,
                       double t_start, double stride, size_t count,
                       curv2d_point_t *out_points);

/* Trig-kernel coefficient initialisers (src/core/trig.c). */
void curv2d_internal_trig_init_single(curv2d_curve_t *curve,
                                      double cx, double cy,
                                      double x_cos, double y_sin);
void curv2d_internal_trig_init_trochoid(curv2d_curve_t *curve,
                                         double base, double ratio, double d,
                                         int epitrochoid);

/* Exact AABB of an ellipse centred at (cx, cy) with semi-axes (a, b) under the
 * curve's affine transform; shared by the circle (a == b == r) and ellipse
 * families. Defined in src/curves/ellipse.c. */
curv2d_status_t curv2d_internal_transformed_ellipse_bounds(
    const curv2d_curve_t *curve,
    double cx, double cy, double a, double b,
    curv2d_bounds_t *out_bounds);

#endif /* CURV2D_INTERNAL_CURVE_INTERNAL_H */
