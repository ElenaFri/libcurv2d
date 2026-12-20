/*
 * libcurv2d - trochoid.h
 *
 * Hypotrochoid and epitrochoid families.
 *
 * Hypotrochoid (pen attached to a circle of radius r rolling INSIDE a fixed
 * circle of radius R):
 *
 *   x(t) = (R - r) cos(t) + d cos(((R - r)/r) t)
 *   y(t) = (R - r) sin(t) - d sin(((R - r)/r) t)
 *
 * Epitrochoid (pen attached to a circle of radius r rolling OUTSIDE a fixed
 * circle of radius R):
 *
 *   x(t) = (R + r) cos(t) - d cos(((R + r)/r) t)
 *   y(t) = (R + r) sin(t) - d sin(((R + r)/r) t)
 *
 * Evaluation is defined for any real t. The geometry is periodic (and the curve
 * closes) only when R : r is rational; the library does NOT infer this from the
 * floating-point ratio, so the reported closure is CURV2D_CLOSURE_UNKNOWN and
 * the suggested domain is a single base revolution [0, 2*pi]. The caller chooses
 * how many windings to sample (see docs/API_DESIGN.md section 7).
 */
#ifndef CURV2D_TROCHOID_H
#define CURV2D_TROCHOID_H

#include <curv2d/types.h>
#include <curv2d/curve.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public, stack-initialisable hypotrochoid parameters. */
typedef struct {
    double R; /* Fixed-circle radius (finite, strictly positive). */
    double r; /* Rolling-circle radius (finite, strictly positive; != 0 keeps
                 the (R-r)/r ratio well defined). */
    double d; /* Pen offset from the rolling centre (finite, >= 0). */
} curv2d_hypotrochoid_params_t;

/* Public, stack-initialisable epitrochoid parameters (same meaning). */
typedef struct {
    double R; /* Fixed-circle radius (finite, strictly positive). */
    double r; /* Rolling-circle radius (finite, strictly positive). */
    double d; /* Pen offset from the rolling centre (finite, >= 0). */
} curv2d_epitrochoid_params_t;

/* Creates a hypotrochoid curve from *params.
 * `params` is copied; the caller keeps ownership of its struct.
 * Returns:
 *   CURV2D_OK               : *out_curve is a new handle (destroy with
 *                             curv2d_curve_destroy),
 *   CURV2D_ERR_NULL_POINTER : params or out_curve is NULL,
 *   CURV2D_ERR_DOMAIN       : R <= 0, r <= 0, d < 0, or any non-finite parameter,
 *   CURV2D_ERR_ALLOC        : allocation failed.
 * On any error, *out_curve is set to NULL. */
curv2d_status_t curv2d_hypotrochoid_create(const curv2d_hypotrochoid_params_t *params,
                                           curv2d_curve_t                    **out_curve);

/* Creates an epitrochoid curve from *params. Same contract and constraints as
 * curv2d_hypotrochoid_create. */
curv2d_status_t curv2d_epitrochoid_create(const curv2d_epitrochoid_params_t *params,
                                          curv2d_curve_t                   **out_curve);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_TROCHOID_H */
