/*
 * libcurv2d - bounds.h
 *
 * Axis-aligned bounding boxes (AABB). Two kinds, kept as separate functions so
 * the caller always knows which they get (exact analytic vs numerical estimate):
 *
 *   - curv2d_curve_bounds_exact:   closed-form, tight bounds. Available for
 *                                  circles and ellipses (including transformed
 *                                  ones); returns CURV2D_ERR_UNSUPPORTED for
 *                                  families without a closed-form AABB.
 *   - curv2d_curve_bounds_sampled: an estimate obtained by sampling; works for
 *                                  any curve and improves with the sample count.
 *
 * Bounds are reported in the curve's output space, i.e. after any affine
 * transform carried by the curve has been applied.
 */
#ifndef CURV2D_BOUNDS_H
#define CURV2D_BOUNDS_H

#include <curv2d/types.h>
#include <curv2d/curve.h>

#ifdef __cplusplus
extern "C" {
#endif

/* An axis-aligned bounding box: every point of the curve satisfies
 * min.x <= x <= max.x and min.y <= y <= max.y. */
typedef struct {
    curv2d_point_t min;
    curv2d_point_t max;
} curv2d_bounds_t;

/* Exact analytic AABB.
 * Returns:
 *   CURV2D_OK                : *out_bounds holds the tight bounds,
 *   CURV2D_ERR_NULL_POINTER  : curve or out_bounds is NULL,
 *   CURV2D_ERR_UNSUPPORTED   : this family has no closed-form AABB (use
 *                              curv2d_curve_bounds_sampled instead),
 *   CURV2D_ERR_NON_FINITE    : the computed bounds are not finite. */
curv2d_status_t curv2d_curve_bounds_exact(const curv2d_curve_t *curve,
                                          curv2d_bounds_t      *out_bounds);

/* Numerical AABB estimate obtained by sampling `curve` with `params` (same
 * sampling conventions as curv2d_curve_sample) and taking the min/max over the
 * sampled points. Works for any family; accuracy grows with the sample count.
 * Returns:
 *   CURV2D_OK                : *out_bounds holds the estimated bounds,
 *   CURV2D_ERR_NULL_POINTER  : curve, params or out_bounds is NULL,
 *   CURV2D_ERR_INVALID_PARAM : invalid sample params,
 *   CURV2D_ERR_OVERFLOW      : the sample count overflows size_t,
 *   CURV2D_ERR_NON_FINITE    : a sampled point was not finite. */
curv2d_status_t curv2d_curve_bounds_sampled(const curv2d_curve_t         *curve,
                                            const curv2d_sample_params_t *params,
                                            curv2d_bounds_t              *out_bounds);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_BOUNDS_H */
