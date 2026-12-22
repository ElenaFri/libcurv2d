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

/* Per-family exact bounding-box function (NULL when the family has no
 * closed-form AABB). It must account for curve->transform. */
typedef curv2d_status_t (*curv2d_bounds_exact_fn)(const curv2d_curve_t *curve,
                                                  curv2d_bounds_t      *out_bounds);

/* The concrete (opaque to callers) curve object.
 *
 * A curve is immutable after creation, which makes concurrent evaluation /
 * sampling with separate output buffers safe. */
struct curv2d_curve {
    curv2d_curve_type_t type;
    const char         *name;             /* Static string. */
    curv2d_interval_t   suggested_domain;
    curv2d_closure_t    closure;
    curv2d_eval_fn         eval;
    curv2d_bounds_exact_fn bounds_exact; /* NULL if no closed-form AABB */
    curv2d_affine_t        transform;  /* applied after eval; identity by default */
    int                    has_transform; /* nonzero when transform is not identity */
    union {
        curv2d_circle_params_t             circle;
        curv2d_ellipse_params_t            ellipse;
        curv2d_hypotrochoid_params_t       hypotrochoid;
        curv2d_epitrochoid_params_t        epitrochoid;
        curv2d_spiral_archimedean_params_t spiral_archimedean;
        curv2d_spiral_logarithmic_params_t spiral_logarithmic;
    } params;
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
double curv2d_internal_param_at(const curv2d_sample_params_t *params,
                                size_t count, size_t i);
void curv2d_internal_eval(const curv2d_curve_t *curve,
                          double t, curv2d_point_t *out_point);

#endif /* CURV2D_INTERNAL_CURVE_INTERNAL_H */
