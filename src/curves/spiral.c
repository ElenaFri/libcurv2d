/*
 * libcurv2d - curves/spiral.c
 *
 * Archimedean and logarithmic spirals.
 *
 *   x(theta) = cx + rho(theta) * cos(theta)
 *   y(theta) = cy + rho(theta) * sin(theta)
 *
 * Archimedean: rho(theta) = a + b * theta
 * Logarithmic: rho(theta) = a * exp(b * theta)
 */
#include <curv2d/spiral.h>

#include <math.h>

#include "internal/curve_internal.h"

static void curv2d_spiral_archimedean_eval(const curv2d_curve_t *curve,
                                           double                t,
                                           curv2d_point_t       *out_point)
{
    const curv2d_spiral_archimedean_params_t *p = &curve->params.spiral_archimedean;
    const double rho = p->a + p->b * t;

    out_point->x = p->cx + rho * cos(t);
    out_point->y = p->cy + rho * sin(t);
}

static void curv2d_spiral_logarithmic_eval(const curv2d_curve_t *curve,
                                           double                t,
                                           curv2d_point_t       *out_point)
{
    const curv2d_spiral_logarithmic_params_t *p = &curve->params.spiral_logarithmic;
    const double rho = p->a * exp(p->b * t);

    out_point->x = p->cx + rho * cos(t);
    out_point->y = p->cy + rho * sin(t);
}

/* Validation common to both spiral families. `require_positive_a` is set for the
 * logarithmic spiral, whose scale must be strictly positive. */
static curv2d_status_t curv2d_spiral_validate(double cx, double cy,
                                              double a, double b,
                                              double theta_min, double theta_max,
                                              int require_positive_a)
{
    if (!isfinite(cx) || !isfinite(cy) || !isfinite(a) || !isfinite(b)
        || !isfinite(theta_min) || !isfinite(theta_max)) {
        return CURV2D_ERR_DOMAIN;
    }
    if (b == 0.0) {
        return CURV2D_ERR_DOMAIN; /* a spiral must have nonzero growth */
    }
    if (theta_min > theta_max) {
        return CURV2D_ERR_DOMAIN;
    }
    if (require_positive_a && a <= 0.0) {
        return CURV2D_ERR_DOMAIN;
    }
    return CURV2D_OK;
}

curv2d_status_t curv2d_spiral_archimedean_create(
    const curv2d_spiral_archimedean_params_t *params,
    curv2d_curve_t                          **out_curve)
{
    curv2d_curve_t *curve;
    curv2d_status_t status;

    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;

    status = curv2d_spiral_validate(params->cx, params->cy, params->a, params->b,
                                    params->theta_min, params->theta_max, 0);
    if (status != CURV2D_OK) {
        return status;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    curve->type = CURV2D_CURVE_SPIRAL;
    curve->name = "archimedean spiral";
    curve->suggested_domain.t_min = params->theta_min;
    curve->suggested_domain.t_max = params->theta_max;
    curve->closure = CURV2D_CLOSURE_OPEN;
    curve->eval = curv2d_spiral_archimedean_eval;
    curve->params.spiral_archimedean = *params;

    *out_curve = curve;
    return CURV2D_OK;
}

curv2d_status_t curv2d_spiral_logarithmic_create(
    const curv2d_spiral_logarithmic_params_t *params,
    curv2d_curve_t                          **out_curve)
{
    curv2d_curve_t *curve;
    curv2d_status_t status;

    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;

    status = curv2d_spiral_validate(params->cx, params->cy, params->a, params->b,
                                    params->theta_min, params->theta_max, 1);
    if (status != CURV2D_OK) {
        return status;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    curve->type = CURV2D_CURVE_SPIRAL;
    curve->name = "logarithmic spiral";
    curve->suggested_domain.t_min = params->theta_min;
    curve->suggested_domain.t_max = params->theta_max;
    curve->closure = CURV2D_CLOSURE_OPEN;
    curve->eval = curv2d_spiral_logarithmic_eval;
    curve->params.spiral_logarithmic = *params;

    *out_curve = curve;
    return CURV2D_OK;
}

curv2d_status_t curv2d_spiral_archimedean_get_params(
    const curv2d_curve_t *curve, curv2d_spiral_archimedean_params_t *out_params)
{
    if (curve == NULL || out_params == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    /* Both spiral families share CURV2D_CURVE_SPIRAL; distinguish by eval. */
    if (curve->type != CURV2D_CURVE_SPIRAL
        || curve->eval != curv2d_spiral_archimedean_eval) {
        return CURV2D_ERR_TYPE_MISMATCH;
    }
    *out_params = curve->params.spiral_archimedean;
    return CURV2D_OK;
}

curv2d_status_t curv2d_spiral_logarithmic_get_params(
    const curv2d_curve_t *curve, curv2d_spiral_logarithmic_params_t *out_params)
{
    if (curve == NULL || out_params == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    if (curve->type != CURV2D_CURVE_SPIRAL
        || curve->eval != curv2d_spiral_logarithmic_eval) {
        return CURV2D_ERR_TYPE_MISMATCH;
    }
    *out_params = curve->params.spiral_logarithmic;
    return CURV2D_OK;
}
