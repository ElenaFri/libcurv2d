/*
 * libcurv2d - curves/ellipse.c
 *
 *   x(t) = cx + a * cos(t)
 *   y(t) = cy + b * sin(t)
 */
#include <curv2d/ellipse.h>

#include <math.h>

#include "internal/curve_internal.h"

static void curv2d_ellipse_eval(const curv2d_curve_t *curve,
                                double                t,
                                curv2d_point_t       *out_point)
{
    const curv2d_ellipse_params_t *p = &curve->params.ellipse;
    out_point->x = p->cx + p->a * cos(t);
    out_point->y = p->cy + p->b * sin(t);
}

/* Exact AABB of an ellipse centred at (cx, cy) with semi-axes (a, b) under
 * the curve's affine transform. Shared by the ellipse and circle families
 * (a circle is an ellipse with a == b == r).
 * A transformed point is
 *   X0 + m00*a*cos + m01*b*sin,  Y0 + m10*a*cos + m11*b*sin
 * whose extents are sqrt((m00*a)^2+(m01*b)^2) and sqrt((m10*a)^2+(m11*b)^2). */
curv2d_status_t curv2d_internal_transformed_ellipse_bounds(
    const curv2d_curve_t *curve,
    double cx, double cy, double a, double b,
    curv2d_bounds_t *out_bounds)
{
    const curv2d_affine_t *m = &curve->transform;
    const double x0 = m->m00 * cx + m->m01 * cy + m->m02;
    const double y0 = m->m10 * cx + m->m11 * cy + m->m12;
    const double hx = sqrt((m->m00 * a) * (m->m00 * a)
                           + (m->m01 * b) * (m->m01 * b));
    const double hy = sqrt((m->m10 * a) * (m->m10 * a)
                           + (m->m11 * b) * (m->m11 * b));

    if (!isfinite(x0) || !isfinite(y0) || !isfinite(hx) || !isfinite(hy)) {
        return CURV2D_ERR_NON_FINITE;
    }
    out_bounds->min.x = x0 - hx;
    out_bounds->max.x = x0 + hx;
    out_bounds->min.y = y0 - hy;
    out_bounds->max.y = y0 + hy;
    return CURV2D_OK;
}

static curv2d_status_t curv2d_ellipse_bounds_exact(const curv2d_curve_t *curve,
                                                   curv2d_bounds_t      *out_bounds)
{
    const curv2d_ellipse_params_t *p = &curve->params.ellipse;
    return curv2d_internal_transformed_ellipse_bounds(curve, p->cx, p->cy,
                                                      p->a, p->b, out_bounds);
}

curv2d_status_t curv2d_ellipse_create(const curv2d_ellipse_params_t *params,
                                      curv2d_curve_t               **out_curve)
{
    curv2d_curve_t *curve;

    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;

    if (!isfinite(params->cx) || !isfinite(params->cy)
        || !isfinite(params->a) || !isfinite(params->b)) {
        return CURV2D_ERR_DOMAIN;
    }
    if (params->a <= 0.0 || params->b <= 0.0) {
        return CURV2D_ERR_DOMAIN;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    curve->type = CURV2D_CURVE_ELLIPSE;
    curve->name = "ellipse";
    curve->suggested_domain.t_min = 0.0;
    curve->suggested_domain.t_max = CURV2D_TWO_PI;
    curve->closure = CURV2D_CLOSURE_CLOSED;
    curve->eval = curv2d_ellipse_eval;
    curve->bounds_exact = curv2d_ellipse_bounds_exact;
    curve->params.ellipse = *params;

    *out_curve = curve;
    return CURV2D_OK;
}

curv2d_status_t curv2d_ellipse_get_params(const curv2d_curve_t    *curve,
                                          curv2d_ellipse_params_t *out_params)
{
    if (curve == NULL || out_params == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    if (curve->type != CURV2D_CURVE_ELLIPSE) {
        return CURV2D_ERR_TYPE_MISMATCH;
    }
    *out_params = curve->params.ellipse;
    return CURV2D_OK;
}
