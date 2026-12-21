/*
 * libcurv2d - ellipse.h
 *
 * Ellipse family (axis-aligned).
 *
 *   x(t) = cx + a * cos(t)
 *   y(t) = cy + b * sin(t)
 *
 * Suggested domain [0, 2*pi]; closure = CLOSED.
 */
#ifndef CURV2D_ELLIPSE_H
#define CURV2D_ELLIPSE_H

#include <curv2d/types.h>
#include <curv2d/curve.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public, stack-initialisable ellipse parameters. */
typedef struct {
    double cx; /* Centre x coordinate (finite). */
    double cy; /* Centre y coordinate (finite). */
    double a;  /* Semi-axis along x (finite, strictly positive). */
    double b;  /* Semi-axis along y (finite, strictly positive). */
} curv2d_ellipse_params_t;

/* Creates an ellipse curve from *params.
 * `params` is copied; the caller keeps ownership of its struct.
 * Returns:
 *   CURV2D_OK               : *out_curve is a new handle (destroy with
 *                             curv2d_curve_destroy),
 *   CURV2D_ERR_NULL_POINTER : params or out_curve is NULL,
 *   CURV2D_ERR_DOMAIN       : a <= 0, b <= 0, or any parameter is non-finite,
 *   CURV2D_ERR_ALLOC        : allocation failed.
 * On any error, *out_curve is set to NULL. */
curv2d_status_t curv2d_ellipse_create(const curv2d_ellipse_params_t *params,
                                      curv2d_curve_t               **out_curve);

/* Reads back an ellipse curve's parameters (the base shape, not any affine
 * transform). Returns CURV2D_OK, CURV2D_ERR_NULL_POINTER, or
 * CURV2D_ERR_TYPE_MISMATCH if the curve is not an ellipse. */
curv2d_status_t curv2d_ellipse_get_params(const curv2d_curve_t    *curve,
                                          curv2d_ellipse_params_t *out_params);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_ELLIPSE_H */
