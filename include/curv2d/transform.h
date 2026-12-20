/*
 * libcurv2d - transform.h
 *
 * 2D affine transforms and a decorator that applies a transform to an existing
 * curve.
 *
 * An affine transform maps a point (x, y) to:
 *
 *   x' = m00 * x + m01 * y + m02
 *   y' = m10 * x + m11 * y + m12
 *
 * Curves are immutable, so curv2d_curve_transformed_create does not mutate the
 * base curve: it returns a new, independent curve (a copy of the base plus the
 * transform). The base can be destroyed independently afterwards.
 */
#ifndef CURV2D_TRANSFORM_H
#define CURV2D_TRANSFORM_H

#include <curv2d/types.h>
#include <curv2d/curve.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A 2D affine transform (the implied third matrix row is [0 0 1]). */
typedef struct {
    double m00, m01, m02;
    double m10, m11, m12;
} curv2d_affine_t;

/* Builders. These are pure value functions and never allocate. */
curv2d_affine_t curv2d_affine_identity(void);
curv2d_affine_t curv2d_affine_translation(double tx, double ty);
curv2d_affine_t curv2d_affine_rotation(double radians);      /* about the origin */
curv2d_affine_t curv2d_affine_scaling(double sx, double sy); /* about the origin */

/* Composition. Returns the transform `a` composed with `b`, i.e. the result
 * applies `b` first and then `a` (matrix product a * b). */
curv2d_affine_t curv2d_affine_multiply(curv2d_affine_t a, curv2d_affine_t b);

/* Creates a new curve that applies `transform` to `base`.
 *
 * `base` is copied, so the returned curve is fully independent of it (destroy
 * each exactly once). The new transform is applied AFTER any transform already
 * carried by `base`, i.e. the effective transform is
 * `transform * base_transform`. The family, name, closure and suggested domain
 * are inherited from `base`.
 *
 * Returns:
 *   CURV2D_OK               : *out_curve is a new handle,
 *   CURV2D_ERR_NULL_POINTER : base, transform or out_curve is NULL,
 *   CURV2D_ERR_DOMAIN       : the transform has a non-finite coefficient,
 *   CURV2D_ERR_ALLOC        : allocation failed.
 * On any error, *out_curve is set to NULL. */
curv2d_status_t curv2d_curve_transformed_create(const curv2d_curve_t  *base,
                                                const curv2d_affine_t *transform,
                                                curv2d_curve_t       **out_curve);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CURV2D_TRANSFORM_H */
