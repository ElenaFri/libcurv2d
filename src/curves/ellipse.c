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
    curve->params.ellipse = *params;

    *out_curve = curve;
    return CURV2D_OK;
}
