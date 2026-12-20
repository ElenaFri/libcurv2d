/*
 * libcurv2d - curves/trochoid.c
 *
 * Hypotrochoid and epitrochoid implementations.
 *
 * Hypotrochoid:
 *   x(t) = (R - r) cos(t) + d cos(((R - r)/r) t)
 *   y(t) = (R - r) sin(t) - d sin(((R - r)/r) t)
 *
 * Epitrochoid:
 *   x(t) = (R + r) cos(t) - d cos(((R + r)/r) t)
 *   y(t) = (R + r) sin(t) - d sin(((R + r)/r) t)
 */
#include <curv2d/trochoid.h>

#include <math.h>

#include "internal/curve_internal.h"

static void curv2d_hypotrochoid_eval(const curv2d_curve_t *curve,
                                     double                t,
                                     curv2d_point_t       *out_point)
{
    const curv2d_hypotrochoid_params_t *p = &curve->params.hypotrochoid;
    const double base = p->R - p->r;        /* radius of the carrier circle */
    const double ratio = base / p->r;       /* (R - r) / r, well defined (r > 0) */

    out_point->x = base * cos(t) + p->d * cos(ratio * t);
    out_point->y = base * sin(t) - p->d * sin(ratio * t);
}

static void curv2d_epitrochoid_eval(const curv2d_curve_t *curve,
                                    double                t,
                                    curv2d_point_t       *out_point)
{
    const curv2d_epitrochoid_params_t *p = &curve->params.epitrochoid;
    const double base = p->R + p->r;        /* radius of the carrier circle */
    const double ratio = base / p->r;       /* (R + r) / r, well defined (r > 0) */

    out_point->x = base * cos(t) - p->d * cos(ratio * t);
    out_point->y = base * sin(t) - p->d * sin(ratio * t);
}

/* Shared parameter validation for both trochoid families. */
static curv2d_status_t curv2d_trochoid_validate(double R, double r, double d)
{
    if (!isfinite(R) || !isfinite(r) || !isfinite(d)) {
        return CURV2D_ERR_DOMAIN;
    }
    if (R <= 0.0 || r <= 0.0 || d < 0.0) {
        return CURV2D_ERR_DOMAIN;
    }
    return CURV2D_OK;
}

curv2d_status_t curv2d_hypotrochoid_create(const curv2d_hypotrochoid_params_t *params,
                                           curv2d_curve_t                    **out_curve)
{
    curv2d_curve_t *curve;
    curv2d_status_t status;

    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;

    status = curv2d_trochoid_validate(params->R, params->r, params->d);
    if (status != CURV2D_OK) {
        return status;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    curve->type = CURV2D_CURVE_HYPOTROCHOID;
    curve->name = "hypotrochoid";
    curve->suggested_domain.t_min = 0.0;
    curve->suggested_domain.t_max = CURV2D_TWO_PI;
    curve->closure = CURV2D_CLOSURE_UNKNOWN;
    curve->eval = curv2d_hypotrochoid_eval;
    curve->params.hypotrochoid = *params;

    *out_curve = curve;
    return CURV2D_OK;
}

curv2d_status_t curv2d_epitrochoid_create(const curv2d_epitrochoid_params_t *params,
                                          curv2d_curve_t                   **out_curve)
{
    curv2d_curve_t *curve;
    curv2d_status_t status;

    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;

    status = curv2d_trochoid_validate(params->R, params->r, params->d);
    if (status != CURV2D_OK) {
        return status;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    curve->type = CURV2D_CURVE_EPITROCHOID;
    curve->name = "epitrochoid";
    curve->suggested_domain.t_min = 0.0;
    curve->suggested_domain.t_max = CURV2D_TWO_PI;
    curve->closure = CURV2D_CLOSURE_UNKNOWN;
    curve->eval = curv2d_epitrochoid_eval;
    curve->params.epitrochoid = *params;

    *out_curve = curve;
    return CURV2D_OK;
}
