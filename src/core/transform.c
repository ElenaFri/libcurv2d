/*
 * libcurv2d - core/transform.c
 *
 * Affine transform builders and the transformed-curve decorator.
 */
#include <curv2d/transform.h>

#include <math.h>

#include "internal/curve_internal.h"

curv2d_affine_t curv2d_affine_identity(void)
{
    curv2d_affine_t m;
    m.m00 = 1.0; m.m01 = 0.0; m.m02 = 0.0;
    m.m10 = 0.0; m.m11 = 1.0; m.m12 = 0.0;
    return m;
}

curv2d_affine_t curv2d_affine_translation(double tx, double ty)
{
    curv2d_affine_t m;
    m.m00 = 1.0; m.m01 = 0.0; m.m02 = tx;
    m.m10 = 0.0; m.m11 = 1.0; m.m12 = ty;
    return m;
}

curv2d_affine_t curv2d_affine_rotation(double radians)
{
    const double c = cos(radians);
    const double s = sin(radians);
    curv2d_affine_t m;
    m.m00 = c; m.m01 = -s; m.m02 = 0.0;
    m.m10 = s; m.m11 =  c; m.m12 = 0.0;
    return m;
}

curv2d_affine_t curv2d_affine_scaling(double sx, double sy)
{
    curv2d_affine_t m;
    m.m00 = sx;  m.m01 = 0.0; m.m02 = 0.0;
    m.m10 = 0.0; m.m11 = sy;  m.m12 = 0.0;
    return m;
}

curv2d_affine_t curv2d_affine_multiply(curv2d_affine_t a, curv2d_affine_t b)
{
    /* Treating each as a 3x3 matrix with last row [0 0 1], result = a * b. */
    curv2d_affine_t r;
    r.m00 = a.m00 * b.m00 + a.m01 * b.m10;
    r.m01 = a.m00 * b.m01 + a.m01 * b.m11;
    r.m02 = a.m00 * b.m02 + a.m01 * b.m12 + a.m02;
    r.m10 = a.m10 * b.m00 + a.m11 * b.m10;
    r.m11 = a.m10 * b.m01 + a.m11 * b.m11;
    r.m12 = a.m10 * b.m02 + a.m11 * b.m12 + a.m12;
    return r;
}

static int curv2d_affine_is_finite(const curv2d_affine_t *m)
{
    return isfinite(m->m00) && isfinite(m->m01) && isfinite(m->m02)
        && isfinite(m->m10) && isfinite(m->m11) && isfinite(m->m12);
}

/* Exact identity test. Valid here because the builders produce exactly these
 * values (or compositions that reduce to them); transforms that are merely
 * "mathematically identity" (e.g. a rotation by 2*pi) do not match and stay
 * on the transformed path, which is the conservative choice. */
static int curv2d_affine_is_identity(const curv2d_affine_t *m)
{
    return m->m00 == 1.0 && m->m11 == 1.0
        && m->m01 == 0.0 && m->m10 == 0.0
        && m->m02 == 0.0 && m->m12 == 0.0;
}

curv2d_status_t curv2d_curve_transformed_create(const curv2d_curve_t  *base,
                                                const curv2d_affine_t *transform,
                                                curv2d_curve_t       **out_curve)
{
    curv2d_curve_t *curve;

    if (base == NULL || transform == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;

    if (!curv2d_affine_is_finite(transform)) {
        return CURV2D_ERR_DOMAIN;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    /* Copy the whole base (family, name, closure, domain, eval, params and its
     * own transform), then compose the new transform on the outside. */
    *curve = *base;
    curve->transform = curv2d_affine_multiply(*transform, base->transform);
    /* Skip the transform at evaluation time when the composed result is
     * exactly the identity (e.g. composing inverse translations). */
    curve->has_transform = !curv2d_affine_is_identity(&curve->transform);

    *out_curve = curve;
    return CURV2D_OK;
}
