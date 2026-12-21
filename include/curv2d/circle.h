/*
 * libcurv2d - circle.h
 *
 * Circle family.
 *
 *   x(t) = cx + r * cos(t)
 *   y(t) = cy + r * sin(t)
 *
 * Suggested domain [0, 2*pi]; closure = CLOSED.
 */
#ifndef CURV2D_CIRCLE_H
#define CURV2D_CIRCLE_H

#include <curv2d/types.h>
#include <curv2d/curve.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public, stack-initialisable circle parameters. */
typedef struct {
    double cx; /* Centre x coordinate (finite). */
    double cy; /* Centre y coordinate (finite). */
    double r;  /* Radius (finite, strictly positive). */
} curv2d_circle_params_t;

/* Creates a circle curve from *params.
 * `params` is copied; the caller keeps ownership of its struct.
 * Returns:
 *   CURV2D_OK               : *out_curve is a new handle (destroy with
 *                             curv2d_curve_destroy),
 *   CURV2D_ERR_NULL_POINTER : params or out_curve is NULL,
 *   CURV2D_ERR_DOMAIN       : r <= 0 or any parameter is non-finite,
 *   CURV2D_ERR_ALLOC        : allocation failed.
 * On any error, *out_curve is set to NULL. */
curv2d_status_t curv2d_circle_create(const curv2d_circle_params_t *params,
                                     curv2d_curve_t              **out_curve);

/* Reads back a circle curve's parameters (the base shape, not any affine
 * transform). Returns CURV2D_OK, CURV2D_ERR_NULL_POINTER, or
 * CURV2D_ERR_TYPE_MISMATCH if the curve is not a circle. */
curv2d_status_t curv2d_circle_get_params(const curv2d_curve_t   *curve,
                                         curv2d_circle_params_t *out_params);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_CIRCLE_H */
