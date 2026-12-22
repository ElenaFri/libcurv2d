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

/* Builds either spiral family: `require_positive_a` is set for the logarithmic
 * spiral (whose scale must be strictly positive), and `name`/`eval_fn` carry
 * the family identity. */
static curv2d_status_t curv2d_build_spiral(double cx, double cy,
                                           double a, double b,
                                           double theta_min, double theta_max,
                                           int require_positive_a,
                                           const char *name,
                                           curv2d_eval_fn eval_fn,
                                           curv2d_curve_t **out_curve)
{
    curv2d_curve_t *curve;
    curv2d_status_t status = curv2d_spiral_validate(cx, cy, a, b,
                                                    theta_min, theta_max,
                                                    require_positive_a);
    if (status != CURV2D_OK) {
        return status;
    }

    curve = curv2d_internal_curve_alloc();
    if (curve == NULL) {
        return CURV2D_ERR_ALLOC;
    }

    curve->type = CURV2D_CURVE_SPIRAL;
    curve->name = name;
    curve->suggested_domain.t_min = theta_min;
    curve->suggested_domain.t_max = theta_max;
    curve->closure = CURV2D_CLOSURE_OPEN;
    curve->eval = eval_fn;
    /* Both spiral param structs share this layout; the union member used for
     * storage is irrelevant to the eval function, which reads its own. */
    curve->params.spiral_archimedean.cx = cx;
    curve->params.spiral_archimedean.cy = cy;
    curve->params.spiral_archimedean.a = a;
    curve->params.spiral_archimedean.b = b;
    curve->params.spiral_archimedean.theta_min = theta_min;
    curve->params.spiral_archimedean.theta_max = theta_max;

    *out_curve = curve;
    return CURV2D_OK;
}

curv2d_status_t curv2d_spiral_archimedean_create(
    const curv2d_spiral_archimedean_params_t *params,
    curv2d_curve_t                          **out_curve)
{
    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;
    return curv2d_build_spiral(params->cx, params->cy, params->a, params->b,
                               params->theta_min, params->theta_max, 0,
                               "archimedean spiral",
                               curv2d_spiral_archimedean_eval, out_curve);
}

curv2d_status_t curv2d_spiral_logarithmic_create(
    const curv2d_spiral_logarithmic_params_t *params,
    curv2d_curve_t                          **out_curve)
{
    if (params == NULL || out_curve == NULL) {
        return CURV2D_ERR_NULL_POINTER;
    }
    *out_curve = NULL;
    return curv2d_build_spiral(params->cx, params->cy, params->a, params->b,
                               params->theta_min, params->theta_max, 1,
                               "logarithmic spiral",
                               curv2d_spiral_logarithmic_eval, out_curve);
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
