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

/* Exact AABB of a circle under the curve's affine transform. A circle is an
 * ellipse with a == b == r, so delegate to the shared closed form. */
static curv2d_status_t curv2d_circle_bounds_exact(const curv2d_curve_t *curve,
                                                  curv2d_bounds_t      *out_bounds)
{
    const curv2d_circle_params_t *p = &curve->params.circle;
    return curv2d_internal_transformed_ellipse_bounds(curve, p->cx, p->cy,
                                                      p->r, p->r, out_bounds);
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
