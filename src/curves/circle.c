/*
 * libcurv2d - curves/circle.c
 *
 *   x(t) = cx + r * cos(t)
 *   y(t) = cy + r * sin(t)
 */
#include <curv2d/circle.h>

#include <math.h>

#include "internal/curve_internal.h"

static void curv2d_circle_eval(const curv2d_curve_t *curve,
                               double                t,
                               curv2d_point_t       *out_point)
{
    const curv2d_circle_params_t *p = &curve->params.circle;
    out_point->x = p->cx + p->r * cos(t);
    out_point->y = p->cy + p->r * sin(t);
}

/* Exact AABB of a circle under the curve's affine transform.
 * A transformed circle point is
 *   X0 + r*(m00*cos + m01*sin),  Y0 + r*(m10*cos + m11*sin)
 * whose extents are r*sqrt(m00^2+m01^2) and r*sqrt(m10^2+m11^2). */
static curv2d_status_t curv2d_circle_bounds_exact(const curv2d_curve_t *curve,
                                                  curv2d_bounds_t      *out_bounds)
{
    const curv2d_circle_params_t *p = &curve->params.circle;
    const curv2d_affine_t *m = &curve->transform;
    const double x0 = m->m00 * p->cx + m->m01 * p->cy + m->m02;
    const double y0 = m->m10 * p->cx + m->m11 * p->cy + m->m12;
    const double hx = p->r * sqrt(m->m00 * m->m00 + m->m01 * m->m01);
    const double hy = p->r * sqrt(m->m10 * m->m10 + m->m11 * m->m11);

    if (!isfinite(x0) || !isfinite(y0) || !isfinite(hx) || !isfinite(hy)) {
        return CURV2D_ERR_NON_FINITE;
    }
    out_bounds->min.x = x0 - hx;
    out_bounds->max.x = x0 + hx;
    out_bounds->min.y = y0 - hy;
    out_bounds->max.y = y0 + hy;
    return CURV2D_OK;
}

curv2d_status_t curv2d_circle_create(const curv2d_circle_params_t *params,
                                     curv2d_curve_t              **out_curve)
{
    curv2d_curve_t *curve;

    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;

    if (!isfinite(params->cx) || !isfinite(params->cy) || !isfinite(params->r)) {
        return CURV2D_ERR_DOMAIN;
    }
    if (params->r <= 0.0) {
        return CURV2D_ERR_DOMAIN;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    curve->type = CURV2D_CURVE_CIRCLE;
    curve->name = "circle";
    curve->suggested_domain.t_min = 0.0;
    curve->suggested_domain.t_max = CURV2D_TWO_PI;
    curve->closure = CURV2D_CLOSURE_CLOSED;
    curve->eval = curv2d_circle_eval;
    curve->bounds_exact = curv2d_circle_bounds_exact;
    curve->params.circle = *params;

    *out_curve = curve;
    return CURV2D_OK;
}

curv2d_status_t curv2d_circle_get_params(const curv2d_curve_t   *curve,
                                         curv2d_circle_params_t *out_params)
{
    if (curve == NULL || out_params == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    if (curve->type != CURV2D_CURVE_CIRCLE) {
        return CURV2D_ERR_TYPE_MISMATCH;
    }
    *out_params = curve->params.circle;
    return CURV2D_OK;
}
