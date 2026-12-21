/*
 * libcurv2d - spiral.h
 *
 * Spiral families, parameterised by the polar angle theta. In both cases:
 *
 *   x(theta) = cx + rho(theta) * cos(theta)
 *   y(theta) = cy + rho(theta) * sin(theta)
 *
 * Archimedean spiral:   rho(theta) = a + b * theta
 * Logarithmic spiral:   rho(theta) = a * exp(b * theta)
 *
 * Spirals are open curves (closure = CURV2D_CLOSURE_OPEN). They have no
 * canonical parameter range, so the caller supplies [theta_min, theta_max],
 * which also becomes the curve's suggested domain. Evaluation is still defined
 * for any real theta; the suggested domain is only advisory.
 *
 * For a logarithmic spiral, rho grows exponentially, so a large theta can
 * overflow to a non-finite value -- this is surfaced as CURV2D_ERR_NON_FINITE
 * by evaluation/sampling, never silently returned.
 */
#ifndef CURV2D_SPIRAL_H
#define CURV2D_SPIRAL_H

#include <curv2d/types.h>
#include <curv2d/curve.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Archimedean spiral parameters: rho(theta) = a + b * theta. */
typedef struct {
    double cx;        /* Centre x coordinate (finite). */
    double cy;        /* Centre y coordinate (finite). */
    double a;         /* Radius at theta = 0 (finite). */
    double b;         /* Radial growth per radian (finite, != 0). */
    double theta_min; /* Suggested domain start (finite). */
    double theta_max; /* Suggested domain end (finite, >= theta_min). */
} curv2d_spiral_archimedean_params_t;

/* Logarithmic spiral parameters: rho(theta) = a * exp(b * theta). */
typedef struct {
    double cx;        /* Centre x coordinate (finite). */
    double cy;        /* Centre y coordinate (finite). */
    double a;         /* Scale / radius at theta = 0 (finite, strictly positive). */
    double b;         /* Growth rate (finite, != 0). */
    double theta_min; /* Suggested domain start (finite). */
    double theta_max; /* Suggested domain end (finite, >= theta_min). */
} curv2d_spiral_logarithmic_params_t;

/* Creates an Archimedean spiral from *params.
 * `params` is copied; the caller keeps ownership of its struct.
 * Returns:
 *   CURV2D_OK               : *out_curve is a new handle (destroy with
 *                             curv2d_curve_destroy),
 *   CURV2D_ERR_NULL_POINTER : params or out_curve is NULL,
 *   CURV2D_ERR_DOMAIN       : b == 0, theta_min > theta_max, or any non-finite
 *                             parameter,
 *   CURV2D_ERR_ALLOC        : allocation failed.
 * On any error, *out_curve is set to NULL. */
curv2d_status_t curv2d_spiral_archimedean_create(
    const curv2d_spiral_archimedean_params_t *params,
    curv2d_curve_t                          **out_curve);

/* Creates a logarithmic spiral from *params. Same contract as the Archimedean
 * constructor, with the additional constraint that a must be strictly positive
 * (otherwise CURV2D_ERR_DOMAIN). */
curv2d_status_t curv2d_spiral_logarithmic_create(
    const curv2d_spiral_logarithmic_params_t *params,
    curv2d_curve_t                          **out_curve);

/* Read back a spiral curve's parameters (the base shape, not any affine
 * transform). Returns CURV2D_OK, CURV2D_ERR_NULL_POINTER, or
 * CURV2D_ERR_TYPE_MISMATCH if the curve is not a spiral of that kind. */
curv2d_status_t curv2d_spiral_archimedean_get_params(
    const curv2d_curve_t *curve, curv2d_spiral_archimedean_params_t *out_params);
curv2d_status_t curv2d_spiral_logarithmic_get_params(
    const curv2d_curve_t *curve, curv2d_spiral_logarithmic_params_t *out_params);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_SPIRAL_H */
