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

/* High-precision pi; M_PI is not part of ISO C, so we define our own. */
#define CURV2D_PI     3.14159265358979323846264338327950288
#define CURV2D_TWO_PI (2.0 * CURV2D_PI)

/* Per-family evaluation function. It performs the raw geometric computation
 * only; finiteness is validated by the generic curv2d_curve_evaluate /
 * samplers, not here. */
typedef void (*curv2d_eval_fn)(const curv2d_curve_t *curve,
                               double                t,
                               curv2d_point_t       *out_point);

/* The concrete (opaque to callers) curve object.
 *
 * A curve is immutable after creation, which makes concurrent evaluation /
 * sampling with separate output buffers safe. */
struct curv2d_curve {
    curv2d_curve_type_t type;
    const char         *name;             /* Static string. */
    curv2d_interval_t   suggested_domain;
    curv2d_closure_t    closure;
    curv2d_eval_fn      eval;
    curv2d_affine_t     transform;  /* applied after eval; identity by default */
    int                 has_transform; /* nonzero when transform is not identity */
    union {
        curv2d_circle_params_t             circle;
        curv2d_ellipse_params_t            ellipse;
        curv2d_hypotrochoid_params_t       hypotrochoid;
        curv2d_epitrochoid_params_t        epitrochoid;
        curv2d_spiral_archimedean_params_t spiral_archimedean;
        curv2d_spiral_logarithmic_params_t spiral_logarithmic;
    } params;
};

/* Allocates and zero-initialises a curve object, or returns NULL on failure.
 * Defined in src/core/curve.c and used by the per-family constructors. */
curv2d_curve_t *curv2d_internal_curve_alloc(void);

#endif /* CURV2D_INTERNAL_CURVE_INTERNAL_H */
